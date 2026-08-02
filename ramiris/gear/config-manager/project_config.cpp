// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#include "project_config.hpp"

#include <toml++/toml.hpp>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace ramiris {
namespace {

std::string read_string(const toml::table& table, std::string_view key,
                        std::string fallback = {})
{
	if (auto value = table[key].value<std::string>()) {
		return *value;
	}
	return fallback;
}

bool read_bool(const toml::table& table, std::string_view key, bool fallback = false)
{
	if (auto value = table[key].value<bool>()) {
		return *value;
	}
	return fallback;
}

std::filesystem::path read_path(const toml::table& table, std::string_view key,
                                std::filesystem::path fallback = {})
{
	const std::string value = read_string(table, key);
	return value.empty() ? std::move(fallback) : std::filesystem::path{value};
}

value to_value(const toml::node& node);

std::vector<value> to_list_value(const toml::array& array)
{
	std::vector<value> values;
	values.reserve(array.size());
	for (const toml::node& item : array) {
		values.push_back(to_value(item));
	}
	return values;
}

std::map<std::string, value> to_map_value(const toml::table& table)
{
	std::map<std::string, value> values;
	for (const auto& [key, node] : table) {
		values.emplace(std::string{key.str()}, to_value(node));
	}
	return values;
}

value to_value(const toml::node& node)
{
	if (const auto* string_value = node.as_string()) {
		return value{string_value->get()};
	}
	if (const auto* integer_value = node.as_integer()) {
		return value{static_cast<std::int64_t>(integer_value->get())};
	}
	if (const auto* boolean_value = node.as_boolean()) {
		return value{boolean_value->get()};
	}
	if (const auto* array_value = node.as_array()) {
		return value{to_list_value(*array_value)};
	}
	if (const auto* table_value = node.as_table()) {
		return value{to_map_value(*table_value)};
	}

	return value{};
}

void read_dependencies(const toml::table& table, project_config& config)
{
	const auto* dependencies = table["dependencies"].as_array();
	if (dependencies == nullptr) {
		return;
	}

	for (const toml::node& dependency_node : *dependencies) {
		if (const auto* dependency_name = dependency_node.as_string()) {
			config.dependencies.push_back(
				dependency_config{dependency_name->get(), {}, {}});
			continue;
		}

		const auto* dependency_table = dependency_node.as_table();
		if (dependency_table == nullptr) {
			throw std::runtime_error{
				"dependencies entries must be strings or tables"};
		}

		dependency_config dependency;
		dependency.name = read_string(*dependency_table, "name");
		if (dependency.name.empty()) {
			throw std::runtime_error{"dependency entry is missing 'name'"};
		}
		dependency.version = read_string(*dependency_table, "version");
		dependency.package_manager =
			read_string(*dependency_table, "package_manager",
			            read_string(*dependency_table, "manager"));
		config.dependencies.push_back(std::move(dependency));
	}
}

void read_string_map(const toml::table& table, std::string_view table_name,
                     std::map<std::string, std::string>& out)
{
	const auto* string_table = table[table_name].as_table();
	if (string_table == nullptr) {
		return;
	}

	for (const auto& [key, node] : *string_table) {
		const auto* string_value = node.as_string();
		if (string_value == nullptr) {
			throw std::runtime_error{
				std::string{table_name} + " values must be strings"};
		}
		out[std::string{key.str()}] = string_value->get();
	}
}

void read_commands(const toml::table& table, project_config& config)
{
	const auto* commands = table["commands"].as_array();
	if (commands == nullptr) {
		return;
	}

	for (const toml::node& command_node : *commands) {
		const auto* command_table = command_node.as_table();
		if (command_table == nullptr) {
			throw std::runtime_error{"commands entries must be tables"};
		}

		plugin_command_config command;
		command.category = read_string(*command_table, "category");
		command.plugin   = read_string(*command_table, "plugin",
		                               read_string(*command_table, "name"));
		command.action   = read_string(*command_table, "action", command.action);
		if (const auto* args = (*command_table)["args"].as_table()) {
			command.args = to_map_value(*args);
		}

		if (command.category.empty()) {
			throw std::runtime_error{"command entry is missing 'category'"};
		}
		if (command.plugin.empty()) {
			throw std::runtime_error{"command entry is missing 'plugin'"};
		}

		config.commands.push_back(std::move(command));
	}
}

void read_variables(const toml::table& table, project_config& config)
{
	const auto* variables = table["variables"].as_table();
	if (variables == nullptr) {
		return;
	}

	config.variables = to_map_value(*variables);
}

} // namespace

project_config load_project_config(const std::filesystem::path& path)
{
	toml::table table;
	try {
		table = toml::parse_file(path.string());
	} catch (const toml::parse_error& error) {
		throw std::runtime_error{"failed to parse project config '" + path.string() +
		                         "': " + std::string{error.description()}};
	}

	project_config config;
	config.name        = read_string(table, "name");
	config.version     = read_string(table, "version", config.version);
	config.description = read_string(table, "description");
	config.author      = read_string(table, "author");
	config.license     = read_string(table, "license");
	config.language    = read_string(table, "language", config.language);
	config.build_system =
		read_string(table, "build_system", read_string(table, "build", config.build_system));
	config.project_type =
		read_string(table, "project_type", read_string(table, "type", config.project_type));
		config.output_path =
			read_path(table, "output_path", read_path(table, "path", config.output_path));
		config.template_root =
			read_path(table, "template_root", read_path(table, "templates", config.template_root));
		config.overwrite = read_bool(table, "overwrite", config.overwrite);

	if (config.name.empty()) {
		throw std::runtime_error{"project config is missing required field 'name'"};
	}

	read_dependencies(table, config);
	read_string_map(table, "plugins", config.plugins);
	read_commands(table, config);
	read_variables(table, config);

	return config;
}

std::string selected_plugin_or_default(const project_config& config,
                                       std::string_view category,
                                       std::string fallback)
{
	const auto exact = config.plugins.find(std::string{category});
	if (exact != config.plugins.end()) {
		return exact->second;
	}

	std::string underscored{category};
	for (char& ch : underscored) {
		if (ch == '-') {
			ch = '_';
		}
	}

	const auto alias = config.plugins.find(underscored);
	if (alias != config.plugins.end()) {
		return alias->second;
	}

	return fallback;
}

void add_default_commands(const project_config& config, project_context& context)
{
	context.add_plugin_command("language",
	                           selected_plugin_or_default(config, "language",
	                                                      config.language));
	context.add_plugin_command("project-type",
	                           selected_plugin_or_default(config, "project-type",
	                                                      config.project_type));
	context.add_plugin_command("build-system",
	                           selected_plugin_or_default(config, "build-system",
	                                                      config.build_system));
}

project_context to_project_context(const project_config& config)
{
	project_context context;
	context.set_project_name(config.name);
	context.set_project_version(config.version);
	context.set_description(config.description);
	context.set_author(config.author);
	context.set_license(config.license);
		context.set_output_dir(config.output_path.string());
		context.set_template_root(config.template_root.string());
		context.set_overwrite_policy(
		config.overwrite
			? project_context::file_overwrite_policy::overwrite_existing
			: project_context::file_overwrite_policy::fail_if_exists);
	context.set_language(config.language);
	context.set_selected("build-system", config.build_system);
	context.set_selected("project-type", config.project_type);

	for (const dependency_config& dependency : config.dependencies) {
		context.add_dependency(dependency.name, dependency.version,
		                       dependency.package_manager);
	}

	for (const auto& [category, plugin_name] : config.plugins) {
		context.set_selected(category, plugin_name);
	}

	if (config.commands.empty()) {
		add_default_commands(config, context);
	} else {
		for (const plugin_command_config& command : config.commands) {
			context.add_plugin_command(command.category, command.plugin, command.action,
			                           command.args);
		}
	}

	for (const auto& [key, variable] : config.variables) {
		context.set_variable(key, variable);
	}

	return context;
}

} // namespace ramiris
