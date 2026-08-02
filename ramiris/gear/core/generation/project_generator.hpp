// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_PROJECT_GENERATOR_H
#define RAMIRIS_PROJECT_GENERATOR_H

#include "project_writer.hpp"
#include "ramiris/plugin_layer/plugin_registry.hpp"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace ramiris {

class project_generator {
public:
	explicit project_generator(const plugin_registry& registry);

	void generate(project_context& context) const;

private:
	const plugin_record* find_command_plugin(
		const project_context::plugin_command& command) const;
		static void resolve_command_args(project_context::plugin_command& command,
		                                 const plugin_record& record);
		static void validate_dependency_order(
			const std::vector<const plugin_record*>& records);
		static bool value_matches_schema_type(const value& val, std::string_view type);
		static value parse_default_value(const command_arg_schema& schema,
		                                 const plugin_record& record);

	const plugin_registry& registry_;
};

inline project_generator::project_generator(const plugin_registry& registry)
	: registry_(registry)
{
}

inline void project_generator::generate(project_context& context) const
{
	if (context.plugin_commands().empty()) {
		throw std::runtime_error{"project has no plugin commands to execute"};
	}

	std::vector<project_context::plugin_command> commands{
		context.plugin_commands().begin(), context.plugin_commands().end()};
	std::vector<const plugin_record*> records;
	records.reserve(commands.size());

	for (project_context::plugin_command& command : commands) {
		const plugin_record* record = find_command_plugin(command);
		resolve_command_args(command, *record);
		records.push_back(record);
	}
	validate_dependency_order(records);

	for (std::size_t index = 0; index < commands.size(); ++index) {
		project_context::plugin_command& command = commands[index];
		const plugin_record* record              = records[index];

		if (command.action != "generate") {
			throw std::runtime_error{"unsupported plugin action '" + command.action +
			                         "' for plugin '" + command.plugin + "'"};
		}

		plugin_instance instance = record->create_instance();
		context.set_current_plugin_command(command);

		try {
			if (!instance->init()) {
				throw std::runtime_error{"plugin init failed: " + record->info.name};
			}
			if (!instance->checkEnvironment()) {
				throw std::runtime_error{"plugin environment check failed: " +
				                         record->info.name};
			}

			instance->generate(context);
			instance->shutdown();
			context.clear_current_plugin_command();
		} catch (...) {
			instance->shutdown();
			context.clear_current_plugin_command();
			throw;
		}
	}

	project_writer::write(context);
}

inline const plugin_record* project_generator::find_command_plugin(
	const project_context::plugin_command& command) const
{
	const auto records = registry_.by_category(command.category);
	std::vector<const plugin_record*> matches;
	for (const plugin_record* record : records) {
		if (record->info.name == command.plugin) {
			matches.push_back(record);
		}
	}

	if (matches.empty()) {
		throw std::runtime_error{"selected " + command.category +
		                         " plugin was not found: " + command.plugin};
	}
	if (matches.size() > 1) {
		throw std::runtime_error{"plugin command is ambiguous because multiple plugins match " +
		                         command.category + "/" + command.plugin};
	}

	return matches.front();
}

inline void project_generator::resolve_command_args(
	project_context::plugin_command& command, const plugin_record& record)
{
	for (const command_arg_schema& schema : record.info.arguments) {
		if (schema.name.empty() || schema.type.empty()) {
			throw std::runtime_error{"plugin '" + record.info.name +
			                         "' exported an invalid command argument schema"};
		}
		if (!is_supported_command_arg_type(schema.type)) {
			throw std::runtime_error{"plugin '" + record.info.name +
			                         "' exported unsupported command argument type '" +
			                         schema.type + "'"};
		}
	}

	for (const command_arg_schema& schema : record.info.arguments) {
		const auto arg = command.args.find(schema.name);
		if (arg == command.args.end()) {
			if (!schema.default_value.empty()) {
				command.args.emplace(schema.name, parse_default_value(schema, record));
				continue;
			}
			if (schema.required) {
				throw std::runtime_error{"plugin '" + record.info.name +
				                         "' requires command arg '" + schema.name + "'"};
			}
			continue;
		}

		if (!value_matches_schema_type(arg->second, schema.type)) {
			throw std::runtime_error{"plugin '" + record.info.name +
			                         "' command arg '" + schema.name +
			                         "' must be " + schema.type};
		}
	}

	for (const auto& [arg_name, arg_value] : command.args) {
		const auto schema =
			std::ranges::find_if(record.info.arguments,
			                     [&arg_name](const command_arg_schema& candidate) {
				                     return candidate.name == arg_name;
			                     });
		if (schema == record.info.arguments.end()) {
			throw std::runtime_error{"plugin '" + record.info.name +
			                         "' does not declare command arg '" + arg_name + "'"};
		}
	}
}

inline void project_generator::validate_dependency_order(
	const std::vector<const plugin_record*>& records)
{
	for (std::size_t index = 0; index < records.size(); ++index) {
		const plugin_record& record = *records[index];
		const std::string plugin_id = record.info.id();
		for (const std::string& dependency : record.info.dependencies) {
			if (!is_qualified_plugin_id(dependency)) {
				throw std::runtime_error{"plugin '" + plugin_id +
				                         "' declares invalid dependency '" + dependency +
				                         "'. Use category/name"};
			}

			bool satisfied = false;
			for (std::size_t previous = 0; previous < index; ++previous) {
				if (records[previous]->info.id() == dependency) {
					satisfied = true;
					break;
				}
			}

			if (!satisfied) {
				throw std::runtime_error{"plugin '" + plugin_id +
				                         "' depends on '" + dependency +
				                         "', which must appear earlier in commands"};
			}
		}
	}
}

inline bool project_generator::value_matches_schema_type(const value& val,
                                                         std::string_view type)
{
	if (type == "string") {
		return val.is_string();
	}
	if (type == "integer") {
		return val.is_integer();
	}
	if (type == "boolean") {
		return val.is_boolean();
	}
	if (type == "list") {
		return val.is_list();
	}
	if (type == "map") {
		return val.is_map();
	}

	throw std::runtime_error{"unsupported command argument schema type: " +
	                         std::string{type}};
}

inline value project_generator::parse_default_value(const command_arg_schema& schema,
                                                    const plugin_record& record)
{
	if (schema.type == "string") {
		return value{std::string_view{schema.default_value}};
	}
	if (schema.type == "integer") {
		std::int64_t parsed = 0;
		const char* begin   = schema.default_value.data();
		const char* end     = schema.default_value.data() + schema.default_value.size();
		const auto [ptr, ec] = std::from_chars(begin, end, parsed);
		if (ec != std::errc{} || ptr != end) {
			throw std::runtime_error{"plugin '" + record.info.name +
			                         "' default for command arg '" + schema.name +
			                         "' must be an integer"};
		}
		return value{parsed};
	}
	if (schema.type == "boolean") {
		if (schema.default_value == "true") {
			return value{true};
		}
		if (schema.default_value == "false") {
			return value{false};
		}
		throw std::runtime_error{"plugin '" + record.info.name +
		                         "' default for command arg '" + schema.name +
		                         "' must be true or false"};
	}
	if (schema.type == "list" || schema.type == "map") {
		throw std::runtime_error{"plugin '" + record.info.name +
		                         "' cannot declare string defaults for " + schema.type +
		                         " command arg '" + schema.name + "'"};
	}

	throw std::runtime_error{"unsupported command argument schema type: " +
	                         schema.type};
}

	} // namespace ramiris

#endif // RAMIRIS_PROJECT_GENERATOR_H
