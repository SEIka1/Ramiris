// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_PROJECT_CONFIG_H
#define RAMIRIS_PROJECT_CONFIG_H

#include "ramiris/gear/core/interface/project_context.hpp"

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace ramiris {

struct dependency_config {
	std::string name;
	std::string version;
	std::string package_manager;
};

struct plugin_command_config {
	std::string category;
	std::string plugin;
	std::string action = "generate";
	std::map<std::string, value> args;
};

struct project_config {
	std::string name;
	std::string version = "0.1.0";
	std::string description;
	std::string author;
	std::string license;
		std::filesystem::path output_path = ".";
		std::filesystem::path template_root = "templates";
		bool overwrite                   = false;
	std::string language              = "cpp";
	std::string build_system          = "cmake";
	std::string project_type          = "console-app";
	std::vector<dependency_config> dependencies;
	std::map<std::string, std::string> plugins;
	std::vector<plugin_command_config> commands;
	std::map<std::string, value> variables;
};

project_config load_project_config(const std::filesystem::path& path);
project_context to_project_context(const project_config& config);

} // namespace ramiris

#endif // RAMIRIS_PROJECT_CONFIG_H
