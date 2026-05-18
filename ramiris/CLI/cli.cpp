// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#include "cli.hpp"

#include "ramiris/gear/config-manager/project_config.hpp"
#include "ramiris/gear/core/generation/project_generator.hpp"
#include "ramiris/plugin_layer/plugin_registry.hpp"

#include <CLI/CLI.hpp>

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace ramiris::cli {
namespace {

std::string join_languages(const std::vector<std::string>& languages)
{
	std::string joined;
	for (std::size_t index = 0; index < languages.size(); ++index) {
		if (index != 0) {
			joined += ", ";
		}
		joined += languages[index];
	}
	return joined;
}

void add_if_present(std::vector<std::filesystem::path>& roots,
                    std::filesystem::path root)
{
	if (!root.empty()) {
		roots.push_back(std::move(root));
	}
}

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
	if (const char* local_app_data = std::getenv("LOCALAPPDATA")) {
		add_if_present(roots,
		               std::filesystem::path{local_app_data} / "Ramiris" / "plugins");
	}
#else
	if (const char* home = std::getenv("HOME")) {
		add_if_present(roots, std::filesystem::path{home} / ".local" / "share" /
		                          "ramiris" / "plugins");
	}
#endif

	return roots;
}

void add_project_plugin_root(std::vector<std::filesystem::path>& roots)
{
	add_if_present(roots, std::filesystem::current_path() / "plugins");
}

std::filesystem::path user_plugin_root()
{
#if defined(_WIN32)
	if (const char* local_app_data = std::getenv("LOCALAPPDATA")) {
		return std::filesystem::path{local_app_data} / "Ramiris" / "plugins";
	}
	throw std::runtime_error{"LOCALAPPDATA is not set; pass --root"};
#else
	if (const char* home = std::getenv("HOME")) {
		return std::filesystem::path{home} / ".local" / "share" /
		       "ramiris" / "plugins";
	}
	throw std::runtime_error{"HOME is not set; pass --root"};
#endif
}

void print_plugin_list(const plugin_registry& registry)
{
	std::map<std::string, std::vector<const discovered_plugin*>> by_category;
	for (const plugin_record& record : registry.records()) {
		by_category[record.info.category].push_back(&record.info);
	}

	if (by_category.empty()) {
		std::cout << "No plugins found\n";
		return;
	}

	for (const auto& [category, plugins] : by_category) {
		std::cout << category << ":\n";
		for (const discovered_plugin* plugin : plugins) {
			std::cout << "  " << plugin->name << " " << plugin->version;
			if (!plugin->languages.empty()) {
				std::cout << " [" << join_languages(plugin->languages) << "]";
			}
			std::cout << "\n";
		}
	}
}

plugin_registry load_registry_with_warnings(
	const std::vector<std::filesystem::path>& plugin_roots)
{
	plugin_scan_result scan_result = plugin_finder{plugin_roots}.scan_with_diagnostics();
	for (const plugin_scan_diagnostic& diagnostic : scan_result.diagnostics) {
		std::cerr << "ramiris: warning: skipped plugin '" << diagnostic.path.string()
		          << "': " << diagnostic.message << "\n";
	}
	return plugin_registry{std::move(scan_result.records)};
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
	if (!std::filesystem::exists(source)) {
		throw std::runtime_error{"plugin source does not exist: " + source.string()};
	}

	std::vector<plugin_record> records;
	if (std::filesystem::is_directory(source)) {
		records = plugin_finder{{source}}.scan();
		if (records.empty()) {
			throw std::runtime_error{"plugin directory contains no manifests: " +
			                         source.string()};
		}
		if (records.size() > 1) {
			throw std::runtime_error{
				"plugin directory contains multiple manifests; pass a manifest path"};
		}
		return std::move(records.front());
	}

	if (!std::filesystem::is_regular_file(source) || !is_manifest_path(source)) {
		throw std::runtime_error{
			"plugin source must be a directory or .ramiris-plugin.toml manifest"};
	}

	const std::filesystem::path source_manifest = absolute_normal(source);
	records = plugin_finder{{source.parent_path()}}.scan();
	auto match = std::ranges::find_if(records, [&](const plugin_record& record) {
		return absolute_normal(record.info.manifest_path) == source_manifest;
	});
	if (match == records.end()) {
		throw std::runtime_error{"failed to read plugin manifest: " + source.string()};
	}

	return std::move(*match);
}

void ensure_regular_non_symlink_file(const std::filesystem::path& path,
                                     std::string_view label)
{
	const std::filesystem::file_status status =
		std::filesystem::symlink_status(path);
	if (std::filesystem::is_symlink(status)) {
		throw std::runtime_error{std::string{label} + " must not be a symlink: " +
		                         path.string()};
	}
	if (!std::filesystem::is_regular_file(status)) {
		throw std::runtime_error{std::string{label} + " must be a regular file: " +
		                         path.string()};
	}
}

void ensure_install_target_writable(const std::filesystem::path& destination,
                                    bool overwrite)
{
	const std::filesystem::file_status status =
		std::filesystem::symlink_status(destination);
	if (!std::filesystem::exists(status)) {
		return;
	}
	if (std::filesystem::is_symlink(status)) {
		throw std::runtime_error{"plugin destination file must not be a symlink: " +
		                         destination.string()};
	}
	if (!std::filesystem::is_regular_file(status)) {
		throw std::runtime_error{"plugin destination file is not a regular file: " +
		                         destination.string()};
	}
	if (!overwrite) {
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
	const auto options = overwrite ? std::filesystem::copy_options::overwrite_existing
	                               : std::filesystem::copy_options::none;
	std::filesystem::copy_file(source, destination, options);
}

void install_plugin(const std::filesystem::path& source,
                    const std::filesystem::path& root,
                    bool overwrite)
{
	plugin_record record = load_single_plugin_candidate(source);
	ensure_regular_non_symlink_file(record.info.manifest_path, "plugin manifest");
	ensure_regular_non_symlink_file(record.info.path, "plugin library");
	record.load_library();

	const std::filesystem::path category_dir = root / record.info.category;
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

void remove_empty_directory_if_possible(const std::filesystem::path& path)
{
	std::error_code ec;
	if (std::filesystem::exists(path, ec) &&
	    std::filesystem::is_directory(path, ec) &&
	    std::filesystem::is_empty(path, ec)) {
		std::filesystem::remove(path, ec);
	}
}

void remove_plugin(std::string_view id, const std::filesystem::path& root)
{
	if (!is_qualified_plugin_id(id)) {
		throw std::runtime_error{"plugin id must have format category/name"};
	}

	plugin_registry registry = plugin_registry::load_from({root});
	const plugin_record* record = registry.find_by_id(id);
	if (record == nullptr) {
		throw std::runtime_error{"installed plugin was not found: " + std::string{id}};
	}

	const std::filesystem::path category_dir = root / record->info.category;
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
	if (category_end == std::string_view::npos) {
		throw std::runtime_error{
			"plugin command must have format category:plugin[:action]"};
	}

	const std::size_t plugin_end = raw.find(':', category_end + 1);

	plugin_command_config command;
	command.category = std::string{raw.substr(0, category_end)};
	if (plugin_end == std::string_view::npos) {
		command.plugin = std::string{raw.substr(category_end + 1)};
	} else {
		command.plugin =
			std::string{raw.substr(category_end + 1, plugin_end - category_end - 1)};
		command.action = std::string{raw.substr(plugin_end + 1)};
	}

	if (command.category.empty() || command.plugin.empty() || command.action.empty()) {
		throw std::runtime_error{
			"plugin command must have format category:plugin[:action]"};
	}

	return command;
}

value parse_cli_value(std::string_view raw)
{
	if (raw == "true") {
		return value{true};
	}
	if (raw == "false") {
		return value{false};
	}

	std::int64_t integer = 0;
	const char* begin    = raw.data();
	const char* end      = raw.data() + raw.size();
	const auto [ptr, ec] = std::from_chars(begin, end, integer);
	if (ec == std::errc{} && ptr == end) {
		return value{integer};
	}

	return value{raw};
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

void ensure_default_commands(project_config& config)
{
	if (!config.commands.empty()) {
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
	if (equals == std::string_view::npos) {
		throw std::runtime_error{
			"command arg must have format category.plugin.arg=value"};
	}

	const std::string_view key   = raw.substr(0, equals);
	const std::string_view value = raw.substr(equals + 1);
	const std::size_t first_dot  = key.find('.');
	const std::size_t second_dot =
		first_dot == std::string_view::npos ? std::string_view::npos
		                                    : key.find('.', first_dot + 1);
	if (first_dot == std::string_view::npos || second_dot == std::string_view::npos) {
		throw std::runtime_error{
			"command arg must have format category.plugin.arg=value"};
	}

	const std::string category{key.substr(0, first_dot)};
	const std::string plugin{
		key.substr(first_dot + 1, second_dot - first_dot - 1)};
	const std::string arg_name{key.substr(second_dot + 1)};
	if (category.empty() || plugin.empty() || arg_name.empty()) {
		throw std::runtime_error{
			"command arg must have format category.plugin.arg=value"};
	}

	auto command = std::ranges::find_if(config.commands,
	                                    [&](const plugin_command_config& candidate) {
		                                    return candidate.category == category &&
		                                           candidate.plugin == plugin;
	                                    });
	if (command == config.commands.end()) {
		throw std::runtime_error{"cannot apply arg override to missing command " +
		                         category + "." + plugin};
	}

	command->args[arg_name] = parse_cli_value(value);
}

} // namespace

int run(int argc, char** argv)
{
	CLI::App app{"Ramiris project generator"};
	app.require_subcommand(1);

	std::vector<std::filesystem::path> plugin_roots = default_plugin_roots();

	std::filesystem::path config_path = std::filesystem::current_path() / ".ramiris.toml";
	std::filesystem::path output_path;
	std::filesystem::path plugin_root_override;
	std::filesystem::path plugin_install_source;
	std::string plugin_remove_id;
	std::vector<std::string> command_overrides;
	std::vector<std::string> arg_overrides;
	bool allow_project_plugins = false;
	bool overwrite_files       = false;
	bool plugin_overwrite      = false;
	bool list_installed        = false;

	CLI::App* init_command = app.add_subcommand("init", "Generate project from config");
	init_command->add_option("-c,--config", config_path, "Project config path")
		->check(CLI::ExistingFile);
	init_command->add_option("--path", output_path, "Override output path from config");
	init_command
		->add_option("--plugins", plugin_roots,
		             "Trusted plugin root directory. Can be passed more than once.")
		->take_all();
	init_command
		->add_flag("--allow-project-plugins", allow_project_plugins,
		           "Also scan ./plugins in the current working directory.");
	init_command
		->add_flag("--overwrite", overwrite_files,
		           "Overwrite generated files that already exist. Symlinks are still rejected.");
	init_command
		->add_option("--command", command_overrides,
		             "Plugin command as category:plugin[:action]. Can be passed more than once.")
		->take_all();
	init_command
		->add_option("--arg", arg_overrides,
		             "Command arg override as category.plugin.arg=value. Can be passed more than once.")
		->take_all();
	init_command->callback([&]() {
		project_config config = load_project_config(config_path);
		if (!output_path.empty()) {
			config.output_path = output_path;
		}
		if (overwrite_files) {
			config.overwrite = true;
		}
		if (!command_overrides.empty()) {
			config.commands.clear();
			for (std::string_view command : command_overrides) {
				config.commands.push_back(parse_plugin_command(command));
			}
		}
		if (!arg_overrides.empty()) {
			ensure_default_commands(config);
			for (std::string_view arg : arg_overrides) {
				apply_arg_override(config, arg);
			}
		}

		if (allow_project_plugins) {
			add_project_plugin_root(plugin_roots);
		}
		plugin_registry registry = load_registry_with_warnings(plugin_roots);
		project_context context  = to_project_context(config);
		project_generator{registry}.generate(context);
		std::cout << "Generated " << context.project_name() << " at "
		          << context.output_dir() << "\n";
	});

	CLI::App* plugin_command = app.add_subcommand("plugin", "Manage plugins");
	plugin_command->require_subcommand(1);

	CLI::App* plugin_list_command =
		plugin_command->add_subcommand("list", "List discovered plugins");
	plugin_list_command
		->add_option("-p,--plugins", plugin_roots,
		             "Trusted plugin root directory. Can be passed more than once.")
		->take_all();
	plugin_list_command
		->add_option("--root", plugin_root_override,
		             "User plugin root used with --installed.");
	plugin_list_command
		->add_flag("--installed", list_installed,
		           "List only plugins installed in the user plugin root.");
	plugin_list_command
		->add_flag("--allow-project-plugins", allow_project_plugins,
		           "Also scan ./plugins in the current working directory.");
	plugin_list_command->callback([&]() {
		if (list_installed) {
			plugin_roots.clear();
			plugin_roots.push_back(plugin_root_override.empty()
				                       ? user_plugin_root()
				                       : plugin_root_override);
		} else if (allow_project_plugins) {
			add_project_plugin_root(plugin_roots);
		}
		print_plugin_list(load_registry_with_warnings(plugin_roots));
	});

	CLI::App* plugin_install_command =
		plugin_command->add_subcommand("install", "Install a trusted plugin");
	plugin_install_command
		->add_option("source", plugin_install_source,
		             "Plugin directory or .ramiris-plugin.toml manifest")
		->required()
		->check(CLI::ExistingPath);
	plugin_install_command
		->add_option("--root", plugin_root_override,
		             "User plugin root. Defaults to the platform Ramiris user plugin directory.");
	plugin_install_command
		->add_flag("--overwrite", plugin_overwrite,
		           "Replace an existing installed plugin file.");
	plugin_install_command->callback([&]() {
		install_plugin(plugin_install_source,
		               plugin_root_override.empty() ? user_plugin_root()
		                                            : plugin_root_override,
		               plugin_overwrite);
	});

	CLI::App* plugin_remove_command =
		plugin_command->add_subcommand("remove", "Remove an installed plugin");
	plugin_remove_command
		->add_option("id", plugin_remove_id, "Plugin id as category/name")
		->required();
	plugin_remove_command
		->add_option("--root", plugin_root_override,
		             "User plugin root. Defaults to the platform Ramiris user plugin directory.");
	plugin_remove_command->callback([&]() {
		remove_plugin(plugin_remove_id,
		              plugin_root_override.empty() ? user_plugin_root()
		                                           : plugin_root_override);
	});

	try {
		app.parse(argc, argv);
		return 0;
	} catch (const CLI::ParseError& error) {
		return app.exit(error);
	} catch (const std::exception& error) {
		std::cerr << "ramiris: " << error.what() << "\n";
		return 1;
	}
}

} // namespace ramiris::cli
