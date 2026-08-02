// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#include "cli.hpp"

#include "cli_internal.hpp"
#include "ramiris/gear/config-manager/project_config.hpp"
#include "ramiris/gear/core/generation/project_generator.hpp"
#include "ramiris/plugin_layer/plugin_registry.hpp"
#include "ramiris/plugin_generator/plugin_generator.hpp"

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
	std::filesystem::path generated_plugin_output_path;
	std::filesystem::path plugin_root_override;
	std::filesystem::path plugin_install_source;
	std::string plugin_remove_id;
	std::string generated_plugin_name;
	std::string generated_plugin_category = "generator";
	std::string generated_plugin_version  = "0.1.0";
	std::string generated_plugin_license  = "UNLICENSED";
	std::vector<std::string> command_overrides;
	std::vector<std::string> arg_overrides;
	std::vector<std::string> generated_plugin_languages;
	std::vector<std::string> generated_plugin_dependencies;
	std::vector<std::string> generated_plugin_args;
	std::vector<std::string> generated_plugin_required_args;
	int generated_plugin_cxx_standard = 26;
	bool allow_project_plugins = false;
	bool overwrite_files       = false;
	bool plugin_overwrite      = false;
	bool generated_plugin_overwrite = false;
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

	CLI::App* generate_plugin_command =
		app.add_subcommand("generate-plugin", "Generate a Ramiris plugin skeleton");
	generate_plugin_command
		->add_option("--name", generated_plugin_name, "Plugin manifest name")
		->required();
	generate_plugin_command
		->add_option("--category", generated_plugin_category,
		             "Plugin category: language, build-system, package-manager, project-type, quality, ci, generator, framework, integration, custom");
	generate_plugin_command
		->add_option("--version", generated_plugin_version, "Plugin version");
	generate_plugin_command
		->add_option("--license", generated_plugin_license, "Plugin license metadata");
	generate_plugin_command
		->add_option("--language", generated_plugin_languages,
		             "Supported language. Can be passed more than once; defaults to cpp.")
		->take_all();
	generate_plugin_command
		->add_option("--dependency", generated_plugin_dependencies,
		             "Required plugin id as category/name. Can be passed more than once.")
		->take_all();
	generate_plugin_command
		->add_option("--arg", generated_plugin_args,
		             "Optional command arg as name:type or name:type=default.")
		->take_all();
	generate_plugin_command
		->add_option("--required-arg", generated_plugin_required_args,
		             "Required command arg as name:type.")
		->take_all();
	generate_plugin_command
		->add_option("--cxx-standard", generated_plugin_cxx_standard,
		             "Plugin C++ standard, from 17 through 26.")
		->check(CLI::Range(17, 26));
	generate_plugin_command
		->add_option("--path", generated_plugin_output_path,
		             "Output directory. Defaults to ./<plugin-name>.");
	generate_plugin_command
		->add_flag("--overwrite", generated_plugin_overwrite,
		           "Overwrite generated skeleton files that already exist. Symlinks are still rejected.");
	generate_plugin_command->callback([&]() {
		plugin_generator_options options;
		options.name         = generated_plugin_name;
		options.category     = generated_plugin_category;
		options.version      = generated_plugin_version;
		options.license      = generated_plugin_license;
		options.cxx_standard = generated_plugin_cxx_standard;
		options.languages    = generated_plugin_languages;
		options.dependencies = generated_plugin_dependencies;
		options.output_dir =
			generated_plugin_output_path.empty()
				? std::filesystem::current_path() / generated_plugin_name
				: generated_plugin_output_path;
		options.overwrite = generated_plugin_overwrite;

		for (std::string_view spec : generated_plugin_args) {
			options.arguments.push_back(parse_plugin_argument_spec(spec, false));
		}
		for (std::string_view spec : generated_plugin_required_args) {
			options.arguments.push_back(parse_plugin_argument_spec(spec, true));
		}

		generate_plugin(options);
		std::cout << "Generated plugin skeleton at " << options.output_dir << "\n";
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
