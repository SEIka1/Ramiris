// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_PLUGIN_GENERATOR_H
#define RAMIRIS_PLUGIN_GENERATOR_H

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace ramiris {

struct generated_plugin_argument {
	std::string name;
	std::string type;
	bool required = false;
	std::string default_value;
	std::string description;
};

struct plugin_generator_options {
	std::string name;
	std::string version = "0.1.0";
	std::string category = "generator";
	std::string license = "UNLICENSED";
	int cxx_standard = 26;
	std::vector<std::string> languages;
	std::vector<std::string> dependencies;
	std::vector<generated_plugin_argument> arguments;
	std::filesystem::path output_dir;
	bool overwrite = false;
};

generated_plugin_argument parse_plugin_argument_spec(std::string_view spec,
                                                     bool required);
void generate_plugin(const plugin_generator_options& options);

} // namespace ramiris

#endif // RAMIRIS_PLUGIN_GENERATOR_H
