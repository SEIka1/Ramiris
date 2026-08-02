// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#include "cli_internal.hpp"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <cstdint>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

namespace ramiris::cli {
namespace {
std::string join_languages(const std::vector<std::string>& languages)
{
	std::string joined;
	for(std::size_t index = 0; index < languages.size(); ++index) {
		if(index != 0) {
			joined += ", ";
		}
		joined += languages[index];
	}
	return joined;
}

void add_if_present(std::vector<std::filesystem::path>& roots,
                    std::filesystem::path root)
{
	if(!root.empty()) {
		roots.push_back(std::move(root));
	}
}

bool is_manifest_path(const std::filesystem::path& path)
{
	return path.filename().string().ends_with(".ramiris-plugin.toml");
}

std::filesystem::path absolute_normal(const std::filesystem::path& path)
{
	return std::filesystem::absolute(path).lexically_normal();
}

plugin_record load_single_plugin_candidate(const std::filesystem::path& source)
{
	if(!std::filesystem::exists(source)) {
		throw std::runtime_error{"plugin source does not exist: " + source.string()};
	}

	std::vector<plugin_record> records;
	if(std::filesystem::is_directory(source)) {
		records = plugin_finder{{source}}.scan();
		if(records.empty()) {
			throw std::runtime_error{"plugin directory contains no manifests: " +
			                         source.string()};
		}
		if(records.size() > 1) {
			throw std::runtime_error{
				"plugin directory contains multiple manifests; pass a manifest path"};
		}
		return std::move(records.front());
	}

	if(!std::filesystem::is_regular_file(source) || !is_manifest_path(source)) {
		throw std::runtime_error{
			"plugin source must be a directory or .ramiris-plugin.toml manifest"};
	}

	const std::filesystem::path source_manifest = absolute_normal(source);
	records                                     = plugin_finder{{source.parent_path()}}.scan();
	auto match                                  = std::ranges::find_if(records, [&](const plugin_record& record) {
		return absolute_normal(record.info.manifest_path) == source_manifest;
	});
	if(match == records.end()) {
		throw std::runtime_error{"failed to read plugin manifest: " + source.string()};
	}

	return std::move(*match);
}

void ensure_regular_non_symlink_file(const std::filesystem::path& path,
                                     std::string_view label)
{
	const std::filesystem::file_status status =
		std::filesystem::symlink_status(path);
	if(std::filesystem::is_symlink(status)) {
		throw std::runtime_error{std::string{label} + " must not be a symlink: " +
		                         path.string()};
	}
	if(!std::filesystem::is_regular_file(status)) {
		throw std::runtime_error{std::string{label} + " must be a regular file: " +
		                         path.string()};
	}
}

void ensure_install_target_writable(const std::filesystem::path& destination,
                                    bool overwrite)
{
	const std::filesystem::file_status status =
		std::filesystem::symlink_status(destination);
	if(!std::filesystem::exists(status)) {
		return;
	}
	if(std::filesystem::is_symlink(status)) {
		throw std::runtime_error{"plugin destination file must not be a symlink: " +
		                         destination.string()};
	}
	if(!std::filesystem::is_regular_file(status)) {
		throw std::runtime_error{"plugin destination file is not a regular file: " +
		                         destination.string()};
	}
	if(!overwrite) {
		throw std::runtime_error{"plugin file already exists; pass --overwrite: " +
		                         destination.string()};
	}
}

void copy_plugin_file(const std::filesystem::path& source,
                      const std::filesystem::path& destination,
                      bool overwrite)
{
	ensure_regular_non_symlink_file(source, "plugin source file");
	ensure_install_target_writable(destination, overwrite);

	std::filesystem::create_directories(destination.parent_path());
	const auto options = overwrite ?
		                     std::filesystem::copy_options::overwrite_existing :
		                     std::filesystem::copy_options::none;
	std::filesystem::copy_file(source, destination, options);
}

void remove_empty_directory_if_possible(const std::filesystem::path& path)
{
	std::error_code ec;
	if(std::filesystem::exists(path, ec) &&
	   std::filesystem::is_directory(path, ec) &&
	   std::filesystem::is_empty(path, ec)) {
		std::filesystem::remove(path, ec);
	}
}

value parse_cli_value(std::string_view raw)
{
	if(raw == "true") {
		return value{true};
	}
	if(raw == "false") {
		return value{false};
	}

	std::int64_t integer = 0;
	const char* begin    = raw.data();
	const char* end      = raw.data() + raw.size();
	const auto [ptr, ec] = std::from_chars(begin, end, integer);
	if(ec == std::errc{} && ptr == end) {
		return value{integer};
	}

	return value{raw};
}

std::string selected_plugin_or_default(const project_config& config,
                                       std::string_view category,
                                       std::string fallback)
{
	const auto exact = config.plugins.find(std::string{category});
	if(exact != config.plugins.end()) {
		return exact->second;
	}

	std::string underscored{category};
	for(char& ch: underscored) {
		if(ch == '-') {
			ch = '_';
		}
	}

	const auto alias = config.plugins.find(underscored);
	if(alias != config.plugins.end()) {
		return alias->second;
	}

	return fallback;
}
} // namespace

std::vector<std::filesystem::path> default_plugin_roots()
{
	std::vector<std::filesystem::path> roots;
#if defined(RAMIRIS_BUILTIN_PLUGIN_ROOT)
	add_if_present(roots, RAMIRIS_BUILTIN_PLUGIN_ROOT);
#endif
#if defined(RAMIRIS_INSTALL_PLUGIN_ROOT)
	add_if_present(roots, RAMIRIS_INSTALL_PLUGIN_ROOT);
#endif
#if defined(_WIN32)
	if(const char* local_app_data = std::getenv("LOCALAPPDATA")) {
		add_if_present(roots,
		               std::filesystem::path{local_app_data} / "Ramiris" / "plugins");
	}
#else
	if(const char* home = std::getenv("HOME")) {
		add_if_present(roots, std::filesystem::path{home} / ".local" / "share" /
		                      "ramiris" / "plugins");
	}
#endif

	return roots;
}

std::filesystem::path user_plugin_root()
{
#if defined(_WIN32)
	if(const char* local_app_data = std::getenv("LOCALAPPDATA")) {
		return std::filesystem::path{local_app_data} / "Ramiris" / "plugins";
	}
	throw std::runtime_error{"LOCALAPPDATA is not set; pass --root"};
#else
	if(const char* home = std::getenv("HOME")) {
		return std::filesystem::path{home} / ".local" / "share" /
		       "ramiris" / "plugins";
	}
	throw std::runtime_error{"HOME is not set; pass --root"};
#endif
}

void add_project_plugin_root(std::vector<std::filesystem::path>& roots)
{
	add_if_present(roots, std::filesystem::current_path() / "plugins");
}

plugin_registry load_registry_with_warnings(
	const std::vector<std::filesystem::path>& plugin_roots)
{
	plugin_scan_result scan_result = plugin_finder{plugin_roots}.scan_with_diagnostics();
	for(const plugin_scan_diagnostic& diagnostic: scan_result.diagnostics) {
		std::cerr << "ramiris: warning: skipped plugin '" << diagnostic.path.string()
			<< "': " << diagnostic.message << "\n";
	}
	return plugin_registry{std::move(scan_result.records)};
}

void print_plugin_list(const plugin_registry& registry)
{
	std::map<std::string, std::vector<const discovered_plugin*> > by_category;
	for(const plugin_record& record: registry.records()) {
		by_category[record.info.category].push_back(&record.info);
	}

	if(by_category.empty()) {
		std::cout << "No plugins found\n";
		return;
	}

	for(const auto& [category, plugins]: by_category) {
		std::cout << category << ":\n";
		for(const discovered_plugin* plugin: plugins) {
			std::cout << "  " << plugin->name << " " << plugin->version;
			if(!plugin->languages.empty()) {
				std::cout << " [" << join_languages(plugin->languages) << "]";
			}
			std::cout << "\n";
		}
	}
}

void install_plugin(const std::filesystem::path& source,
                    const std::filesystem::path& root,
                    bool overwrite)
{
	plugin_record record = load_single_plugin_candidate(source);
	ensure_regular_non_symlink_file(record.info.manifest_path, "plugin manifest");
	ensure_regular_non_symlink_file(record.info.path, "plugin library");
	record.load_library();

	const std::filesystem::path category_dir   = root / record.info.category;
	const std::filesystem::path library_target =
		category_dir / record.info.path.filename();
	const std::filesystem::path manifest_target =
		category_dir / (record.info.path.stem().string() + ".ramiris-plugin.toml");

	ensure_install_target_writable(library_target, overwrite);
	ensure_install_target_writable(manifest_target, overwrite);
	copy_plugin_file(record.info.path, library_target, overwrite);
	copy_plugin_file(record.info.manifest_path, manifest_target, overwrite);

	std::cout << "Installed " << record.info.id() << " " << record.info.version
		<< " to " << category_dir << "\n";
}

void remove_plugin(std::string_view id, const std::filesystem::path& root)
{
	if(!is_qualified_plugin_id(id)) {
		throw std::runtime_error{"plugin id must have format category/name"};
	}

	plugin_registry registry    = plugin_registry::load_from({root});
	const plugin_record* record = registry.find_by_id(id);
	if(record == nullptr) {
		throw std::runtime_error{"installed plugin was not found: " + std::string{id}};
	}

	const std::filesystem::path category_dir  = root / record->info.category;
	const std::filesystem::path manifest_path = record->info.manifest_path;
	const std::filesystem::path library_path  = record->info.path;

	std::filesystem::remove(manifest_path);
	std::filesystem::remove(library_path);
	remove_empty_directory_if_possible(category_dir);

	std::cout << "Removed " << id << " from " << root << "\n";
}

plugin_command_config parse_plugin_command(std::string_view raw)
{
	const std::size_t category_end = raw.find(':');
	if(category_end == std::string_view::npos) {
		throw std::runtime_error{
			"plugin command must have format category:plugin[:action]"};
	}

	const std::size_t plugin_end = raw.find(':', category_end + 1);

	plugin_command_config command;
	command.category = std::string{raw.substr(0, category_end)};
	if(plugin_end == std::string_view::npos) {
		command.plugin = std::string{raw.substr(category_end + 1)};
	}
	else {
		command.plugin =
			std::string{raw.substr(category_end + 1, plugin_end - category_end - 1)};
		command.action = std::string{raw.substr(plugin_end + 1)};
	}

	if(command.category.empty() || command.plugin.empty() || command.action.empty()) {
		throw std::runtime_error{
			"plugin command must have format category:plugin[:action]"};
	}

	return command;
}

void ensure_default_commands(project_config& config)
{
	if(!config.commands.empty()) {
		return;
	}

	config.commands.push_back(plugin_command_config{
		"language",
		selected_plugin_or_default(config, "language", config.language),
		"generate",
		{},
	});
	config.commands.push_back(plugin_command_config{
		"project-type",
		selected_plugin_or_default(config, "project-type", config.project_type),
		"generate",
		{},
	});
	config.commands.push_back(plugin_command_config{
		"build-system",
		selected_plugin_or_default(config, "build-system", config.build_system),
		"generate",
		{},
	});
}

void apply_arg_override(project_config& config, std::string_view raw)
{
	const std::size_t equals = raw.find('=');
	if(equals == std::string_view::npos) {
		throw std::runtime_error{
			"command arg must have format category.plugin.arg=value"};
	}

	const std::string_view key   = raw.substr(0, equals);
	const std::string_view val   = raw.substr(equals + 1);
	const std::size_t first_dot  = key.find('.');
	const std::size_t second_dot =
		first_dot == std::string_view::npos ? std::string_view::npos : key.find('.', first_dot + 1);
	if(first_dot == std::string_view::npos || second_dot == std::string_view::npos) {
		throw std::runtime_error{
			"command arg must have format category.plugin.arg=value"};
	}

	const std::string category{key.substr(0, first_dot)};
	const std::string plugin{
		key.substr(first_dot + 1, second_dot - first_dot - 1)};
	const std::string arg_name{key.substr(second_dot + 1)};
	if(category.empty() || plugin.empty() || arg_name.empty()) {
		throw std::runtime_error{
			"command arg must have format category.plugin.arg=value"};
	}

	auto command = std::ranges::find_if(config.commands,
	                                    [&](const plugin_command_config& candidate) {
		                                    return candidate.category == category &&
		                                           candidate.plugin == plugin;
	                                    });
	if(command == config.commands.end()) {
		throw std::runtime_error{"cannot apply arg override to missing command " +
		                         category + "." + plugin};
	}

	command->args[arg_name] = parse_cli_value(val);
}
} // namespace ramiris::cli
