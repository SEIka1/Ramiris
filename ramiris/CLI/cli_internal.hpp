// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_CLI_INTERNAL_H
#define RAMIRIS_CLI_INTERNAL_H

#include "ramiris/gear/config-manager/project_config.hpp"
#include "ramiris/plugin_layer/plugin_registry.hpp"

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace ramiris::cli {

std::vector<std::filesystem::path> default_plugin_roots();
std::filesystem::path user_plugin_root();
void add_project_plugin_root(std::vector<std::filesystem::path>& roots);

plugin_registry load_registry_with_warnings(
	const std::vector<std::filesystem::path>& plugin_roots);
void print_plugin_list(const plugin_registry& registry);

void install_plugin(const std::filesystem::path& source,
                    const std::filesystem::path& root,
                    bool overwrite);
void remove_plugin(std::string_view id, const std::filesystem::path& root);

plugin_command_config parse_plugin_command(std::string_view raw);
void ensure_default_commands(project_config& config);
void apply_arg_override(project_config& config, std::string_view raw);

} // namespace ramiris::cli

#endif // RAMIRIS_CLI_INTERNAL_H
