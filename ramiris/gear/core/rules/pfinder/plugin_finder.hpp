// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_PLUGIN_FINDER_H
#define RAMIRIS_PLUGIN_FINDER_H

#include "../../interface/interfaces/plugin_base.hpp"
#include "../../platform/dynamic_loader.hpp"

#include <toml++/toml.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ramiris {

using ramiris_check_api_version_fn = bool (*)(int, int, int);
using ramiris_create_plugin_fn     = IPlugin* (*)();
using ramiris_destroy_plugin_fn    = void (*)(IPlugin*);
using ramiris_plugin_descriptor_fn = const plugin_descriptor* (*)();

struct plugin_deleter {
	ramiris_destroy_plugin_fn destroy = nullptr;

	void operator()(IPlugin* plugin) const;
};

using plugin_instance = std::unique_ptr<IPlugin, plugin_deleter>;

struct discovered_plugin {
	std::filesystem::path path;
	std::filesystem::path manifest_path;
	std::string name;
	std::string version;
	std::string category;
	std::string license;
	std::vector<std::string> languages;
	std::vector<std::string> dependencies;
	std::vector<command_arg_schema> arguments;
	std::string sdk_version;
	std::string compiler_id;
	std::string compiler_version;
	int cxx_standard = 0;
	std::string platform_id;

	std::string id() const;
};

struct plugin_scan_diagnostic {
	std::filesystem::path path;
	std::string message;
};

struct plugin_record {
	plugin_record() = default;
	plugin_record(plugin_record&&) noexcept = default;
	plugin_record& operator=(plugin_record&&) noexcept = default;

	plugin_record(const plugin_record&)            = delete;
	plugin_record& operator=(const plugin_record&) = delete;

	plugin_instance create_instance() const;
	void load_library() const;

	discovered_plugin info;
	mutable dynamic_library library;
	mutable ramiris_create_plugin_fn create   = nullptr;
	mutable ramiris_destroy_plugin_fn destroy = nullptr;
};

struct plugin_scan_result {
	std::vector<plugin_record> records;
	std::vector<plugin_scan_diagnostic> diagnostics;
};

class plugin_finder {
	friend struct plugin_record;

public:
	plugin_finder() = default;
	explicit plugin_finder(std::vector<std::filesystem::path> roots);

	void add_root(std::filesystem::path root);
	const std::vector<std::filesystem::path>& roots() const noexcept;

	std::vector<plugin_record> scan() const;
	plugin_scan_result scan_with_diagnostics() const;

private:
	static bool is_plugin_manifest(const std::filesystem::path& path);
	static std::filesystem::path resolve_plugin_library(
		const std::filesystem::path& manifest_path, std::string_view library);
	static std::vector<std::string> copy_string_array(const char* const* values,
	                                                  std::size_t count);
	static std::vector<command_arg_schema> copy_argument_array(
		const plugin_argument_descriptor* values, std::size_t count);
	static std::vector<std::string> read_string_array(const toml::table& table,
	                                                  std::string_view key);
	static std::vector<command_arg_schema> read_argument_schemas(
		const toml::table& table);
	static void validate_discovered_plugin(const discovered_plugin& plugin);
	static void validate_descriptor_matches_manifest(const plugin_descriptor* descriptor,
	                                                 const discovered_plugin& manifest);
	static plugin_record inspect_manifest(const std::filesystem::path& path);

	std::vector<std::filesystem::path> roots_;
};

inline void plugin_deleter::operator()(IPlugin* plugin) const
{
	if (plugin != nullptr && destroy != nullptr) {
		destroy(plugin);
	}
}

inline plugin_instance plugin_record::create_instance() const
{
	load_library();
	if (create == nullptr || destroy == nullptr) {
		throw std::logic_error{"plugin record cannot create plugin instances"};
	}

	return plugin_instance{create(), plugin_deleter{destroy}};
}

inline void plugin_record::load_library() const
{
	if (library.is_open()) {
		return;
	}

	library = dynamic_library::open(info.path);

	const auto check_api_version =
		reinterpret_cast<ramiris_check_api_version_fn>(
			library.symbol("ramiris_check_api_version"));
	if (!check_api_version(RAMIRIS_API_MAJOR, RAMIRIS_API_MINOR, RAMIRIS_API_PATCH)) {
		throw std::runtime_error{"plugin API version is incompatible: " + info.path.string()};
	}

	const auto descriptor_fn =
		reinterpret_cast<ramiris_plugin_descriptor_fn>(
			library.symbol("ramiris_plugin_descriptor"));
	const plugin_descriptor* descriptor = descriptor_fn();
	if (!plugin_descriptor_abi_compatible(descriptor)) {
		throw std::runtime_error{"plugin descriptor ABI is incompatible: " +
		                         info.path.string()};
	}
	if (!plugin_descriptor_toolchain_compatible(descriptor)) {
		throw std::runtime_error{"plugin toolchain/platform is incompatible: " +
		                         info.path.string()};
	}

	plugin_finder::validate_descriptor_matches_manifest(descriptor, info);

	create =
		reinterpret_cast<ramiris_create_plugin_fn>(
			library.symbol("ramiris_create_plugin"));
	destroy =
		reinterpret_cast<ramiris_destroy_plugin_fn>(
			library.symbol("ramiris_destroy_plugin"));
}

inline std::string discovered_plugin::id() const
{
	return make_plugin_id(category, name);
}

inline plugin_finder::plugin_finder(std::vector<std::filesystem::path> roots)
	: roots_(std::move(roots))
{
}

inline void plugin_finder::add_root(std::filesystem::path root)
{
	roots_.push_back(std::move(root));
}

inline const std::vector<std::filesystem::path>& plugin_finder::roots() const noexcept
{
	return roots_;
}

inline std::vector<plugin_record> plugin_finder::scan() const
{
	std::vector<plugin_record> records;

	for (const std::filesystem::path& root : roots_) {
		if (!std::filesystem::exists(root)) {
			continue;
		}

		for (const std::filesystem::directory_entry& entry :
		     std::filesystem::recursive_directory_iterator{root}) {
			if (!entry.is_regular_file() || !is_plugin_manifest(entry.path())) {
				continue;
			}

			records.push_back(inspect_manifest(entry.path()));
		}
	}

	std::ranges::sort(records, {}, [](const plugin_record& record) {
		return record.info.path.generic_string();
	});

	return records;
}

inline plugin_scan_result plugin_finder::scan_with_diagnostics() const
{
	plugin_scan_result result;

	for (const std::filesystem::path& root : roots_) {
		if (!std::filesystem::exists(root)) {
			continue;
		}

		for (const std::filesystem::directory_entry& entry :
		     std::filesystem::recursive_directory_iterator{root}) {
			if (!entry.is_regular_file() || !is_plugin_manifest(entry.path())) {
				continue;
			}

			try {
				result.records.push_back(inspect_manifest(entry.path()));
			} catch (const std::exception& error) {
				result.diagnostics.push_back(
					plugin_scan_diagnostic{entry.path(), error.what()});
			}
		}
	}

	std::ranges::sort(result.records, {}, [](const plugin_record& record) {
		return record.info.path.generic_string();
	});

	return result;
}

inline bool plugin_finder::is_plugin_manifest(const std::filesystem::path& path)
{
	const std::string filename = path.filename().string();
	return filename.ends_with(".ramiris-plugin.toml");
}

inline std::filesystem::path plugin_finder::resolve_plugin_library(
	const std::filesystem::path& manifest_path, std::string_view library)
{
	if (library.empty()) {
		throw std::runtime_error{"plugin manifest is missing 'library'"};
	}

	const std::filesystem::path library_name{library};
	if (library_name.is_absolute() || library_name.has_parent_path()) {
		throw std::runtime_error{"plugin manifest library must be a file name"};
	}

	if (library_name.has_extension()) {
		return manifest_path.parent_path() / library_name;
	}

#if defined(_WIN32)
	return manifest_path.parent_path() / (std::string{library} + ".dll");
#elif defined(__APPLE__)
	const std::filesystem::path so_path =
		manifest_path.parent_path() / (std::string{library} + ".so");
	if (std::filesystem::exists(so_path)) {
		return so_path;
	}
	return manifest_path.parent_path() / (std::string{library} + ".dylib");
#else
	return manifest_path.parent_path() / (std::string{library} + ".so");
#endif
}

inline std::vector<std::string> plugin_finder::copy_string_array(
	const char* const* values, std::size_t count)
{
	std::vector<std::string> copied;
	copied.reserve(count);

	if (values == nullptr && count != 0) {
		throw std::runtime_error{"plugin descriptor string array is null but count is non-zero"};
	}

	for (std::size_t index = 0; index < count; ++index) {
		if (values[index] == nullptr || std::string_view{values[index]}.empty()) {
			throw std::runtime_error{"plugin descriptor contains an empty string entry"};
		}
		copied.emplace_back(values[index]);
	}

	return copied;
}

inline std::vector<command_arg_schema> plugin_finder::copy_argument_array(
	const plugin_argument_descriptor* values, std::size_t count)
{
	std::vector<command_arg_schema> copied;
	copied.reserve(count);

	if (values == nullptr && count != 0) {
		throw std::runtime_error{"plugin argument schema is null but count is non-zero"};
	}

	for (std::size_t index = 0; index < count; ++index) {
		const plugin_argument_descriptor& value = values[index];
		if (value.name == nullptr || std::string_view{value.name}.empty()) {
			throw std::runtime_error{"plugin argument schema contains an empty name"};
		}
		if (value.type == nullptr || std::string_view{value.type}.empty()) {
			throw std::runtime_error{"plugin argument schema contains an empty type"};
		}
		if (!is_supported_command_arg_type(value.type)) {
			throw std::runtime_error{"plugin argument schema contains unsupported type '" +
			                         std::string{value.type} + "'"};
		}

		copied.push_back(command_arg_schema{
			value.name,
			value.type,
			value.required,
			value.default_value == nullptr ? "" : value.default_value,
			value.description == nullptr ? "" : value.description,
		});
	}

	return copied;
}

inline std::vector<std::string> plugin_finder::read_string_array(
	const toml::table& table, std::string_view key)
{
	std::vector<std::string> result;
	const auto* array = table[key].as_array();
	if (array == nullptr) {
		return result;
	}

	result.reserve(array->size());
	for (const toml::node& node : *array) {
		const auto* value = node.as_string();
		if (value == nullptr || value->get().empty()) {
			throw std::runtime_error{"plugin manifest array '" + std::string{key} +
			                         "' must contain non-empty strings"};
		}
		result.push_back(value->get());
	}
	return result;
}

inline std::vector<command_arg_schema> plugin_finder::read_argument_schemas(
	const toml::table& table)
{
	std::vector<command_arg_schema> result;
	const auto* arguments = table["arguments"].as_array();
	if (arguments == nullptr) {
		return result;
	}

	result.reserve(arguments->size());
	for (const toml::node& node : *arguments) {
		const auto* argument = node.as_table();
		if (argument == nullptr) {
			throw std::runtime_error{"plugin manifest argument entries must be tables"};
		}

		command_arg_schema schema;
		if (auto name = (*argument)["name"].value<std::string>()) {
			schema.name = *name;
		}
		if (auto type = (*argument)["type"].value<std::string>()) {
			schema.type = *type;
		}
		if (auto required = (*argument)["required"].value<bool>()) {
			schema.required = *required;
		}
		if (auto default_value = (*argument)["default"].value<std::string>()) {
			schema.default_value = *default_value;
		}
		if (auto description = (*argument)["description"].value<std::string>()) {
			schema.description = *description;
		}

		if (schema.name.empty() || schema.type.empty()) {
			throw std::runtime_error{
				"plugin manifest argument entries require name and type"};
		}
		if (!is_supported_command_arg_type(schema.type)) {
			throw std::runtime_error{"plugin manifest argument '" + schema.name +
			                         "' uses unsupported type '" + schema.type + "'"};
		}

		result.push_back(std::move(schema));
	}

	return result;
}

inline void plugin_finder::validate_discovered_plugin(
	const discovered_plugin& plugin)
{
	if (plugin.name.empty()) {
		throw std::runtime_error{"plugin descriptor is missing name"};
	}
	if (plugin.version.empty()) {
		throw std::runtime_error{"plugin descriptor is missing version"};
	}
	if (plugin.license.empty()) {
		throw std::runtime_error{"plugin manifest is missing license"};
	}
	if (plugin.category.empty()) {
		throw std::runtime_error{"plugin descriptor is missing category"};
	}

	const std::string plugin_id = plugin.id();
	if (!is_qualified_plugin_id(plugin_id)) {
		throw std::runtime_error{"plugin descriptor has invalid id '" + plugin_id + "'"};
	}

	for (const std::string& dependency : plugin.dependencies) {
		if (!is_qualified_plugin_id(dependency)) {
			throw std::runtime_error{"plugin '" + plugin_id +
			                         "' declares dependency '" + dependency +
			                         "' but dependencies must use category/name"};
		}
		if (dependency == plugin_id) {
			throw std::runtime_error{"plugin '" + plugin_id +
			                         "' cannot depend on itself"};
		}
	}
}

inline void plugin_finder::validate_descriptor_matches_manifest(
	const plugin_descriptor* descriptor,
	const discovered_plugin& manifest)
{
	if (descriptor == nullptr) {
		throw std::runtime_error{"plugin descriptor is null"};
	}

	const std::string descriptor_name =
		descriptor->name == nullptr ? "" : descriptor->name;
	const std::string descriptor_category =
		descriptor->category == nullptr ? "" : descriptor->category;
	const std::string descriptor_version =
		descriptor->version == nullptr ? "" : descriptor->version;

	if (descriptor_name != manifest.name ||
	    descriptor_category != manifest.category ||
	    descriptor_version != manifest.version) {
		throw std::runtime_error{"plugin native descriptor does not match manifest for '" +
		                         manifest.id() + "'"};
	}

	const std::vector<std::string> descriptor_languages =
		copy_string_array(descriptor->languages, descriptor->language_count);
	const std::vector<std::string> descriptor_dependencies =
		copy_string_array(descriptor->dependencies, descriptor->dependency_count);
	const std::vector<command_arg_schema> descriptor_arguments =
		copy_argument_array(descriptor->arguments, descriptor->argument_count);

	if (descriptor_languages != manifest.languages ||
	    descriptor_dependencies != manifest.dependencies ||
	    descriptor_arguments.size() != manifest.arguments.size()) {
		throw std::runtime_error{"plugin native descriptor metadata differs from manifest for '" +
		                         manifest.id() + "'"};
	}

	for (std::size_t index = 0; index < descriptor_arguments.size(); ++index) {
		const command_arg_schema& left  = descriptor_arguments[index];
		const command_arg_schema& right = manifest.arguments[index];
		if (left.name != right.name || left.type != right.type ||
		    left.required != right.required ||
		    left.default_value != right.default_value ||
		    left.description != right.description) {
			throw std::runtime_error{
				"plugin native argument schema differs from manifest for '" +
				manifest.id() + "'"};
		}
	}
}

inline plugin_record plugin_finder::inspect_manifest(const std::filesystem::path& path)
{
	toml::table table;
	try {
		table = toml::parse_file(path.string());
	} catch (const toml::parse_error& error) {
		throw std::runtime_error{"failed to parse plugin manifest '" + path.string() +
		                         "': " + std::string{error.description()}};
	}

	plugin_record record;
	const std::int64_t schema = table["schema"].value_or(std::int64_t{0});
	if (schema != 1) {
		throw std::runtime_error{"unsupported plugin manifest schema in '" +
		                         path.string() + "'"};
	}

	if (auto name = table["name"].value<std::string>()) {
		record.info.name = *name;
	}
	if (auto version = table["version"].value<std::string>()) {
		record.info.version = *version;
	}
	if (auto category = table["category"].value<std::string>()) {
		record.info.category = *category;
	}
	if (auto license = table["license"].value<std::string>()) {
		record.info.license = *license;
	}

	const std::string library =
		table["library"].value_or(std::string{record.info.name});
	record.info.manifest_path = path;
	record.info.path = resolve_plugin_library(path, library);
	if (!std::filesystem::exists(record.info.path)) {
		throw std::runtime_error{"plugin library referenced by manifest does not exist: " +
		                         record.info.path.string()};
	}

	record.info.languages    = read_string_array(table, "languages");
	record.info.dependencies = read_string_array(table, "dependencies");
	record.info.arguments    = read_argument_schemas(table);
	record.info.sdk_version  = table["sdk_version"].value_or(std::string{});
	record.info.compiler_id  = table["compiler_id"].value_or(std::string{});
	record.info.compiler_version =
		table["compiler_version"].value_or(std::string{});
	record.info.cxx_standard =
		static_cast<int>(table["cxx_standard"].value_or(std::int64_t{0}));
	if (record.info.cxx_standard < 17 || record.info.cxx_standard > 26) {
		throw std::runtime_error{"plugin manifest cxx_standard must be between 17 and 26"};
	}
	record.info.platform_id = table["platform"].value_or(std::string{});
	validate_discovered_plugin(record.info);

	return record;
}

} // namespace ramiris

#endif // RAMIRIS_PLUGIN_FINDER_H
