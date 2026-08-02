// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#include "cli.hpp"

#include "cli_internal.hpp"
#include "ramiris/gear/config-manager/project_config.hpp"
#include "ramiris/gear/core/generation/project_generator.hpp"
#include "ramiris/plugin_layer/plugin_registry.hpp"

#include <CLI/CLI.hpp>

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace ramiris::cli {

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
