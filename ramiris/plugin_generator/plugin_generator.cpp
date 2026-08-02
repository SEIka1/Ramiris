// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#include "plugin_generator.hpp"

#include "ramiris/gear/core/generation/project_writer.hpp"
#include "ramiris/gear/core/interface/metadata.hpp"
#include "ramiris/gear/core/interface/value.hpp"
#include "ramiris/gear/template-engine/template_engine.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace ramiris {
namespace {

constexpr std::string_view cpp_template = R"(#include "ramiris/gear/core/interface/interfaces/{{ interface_header }}"
#include "ramiris/gear/core/interface/registration.hpp"

#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace {

inline constexpr const char* {{ metadata_prefix }}_LANGUAGES[] = {
{{ language_literals }}};
{{#if has_dependencies }}
inline constexpr const char* {{ metadata_prefix }}_DEPENDENCIES[] = {
{{ dependency_literals }}};
{{/if }}{{#if has_arguments }}
inline constexpr ramiris::plugin_argument_descriptor {{ metadata_prefix }}_ARGUMENTS[] = {
{{ argument_descriptors }}};
{{/if }}
class {{ class_name }} final : public ramiris::{{ base_class }} {
public:
	std::string name() const override
	{
		return "{{ plugin_name }}";
	}

	std::string version() const override
	{
		return "{{ plugin_version }}";
	}

	std::vector<std::string_view> languages() const override
	{
		return {
{{ language_return_values }}		};
	}
{{#if has_dependencies }}
	std::vector<std::string> dependencies() const override
	{
		return {
{{ dependency_return_values }}		};
	}
{{/if }}{{#if has_arguments }}
	std::vector<ramiris::command_arg_schema> command_args() const override
	{
		return {
{{ argument_schema_values }}		};
	}
{{/if }}{{ category_methods }}
};

} // namespace

RAMIRIS_PLUGIN_WITH_STATIC_METADATA(
	{{ class_name }},
	"{{ plugin_name }}",
	"{{ plugin_version }}",
	"{{ category }}",
	{{ metadata_prefix }}_LANGUAGES,
	std::size({{ metadata_prefix }}_LANGUAGES),
{{#if has_dependencies }}	{{ metadata_prefix }}_DEPENDENCIES,
	std::size({{ metadata_prefix }}_DEPENDENCIES),
{{/if }}{{#if no_dependencies }}	nullptr,
	0,
{{/if }}{{#if has_arguments }}	{{ metadata_prefix }}_ARGUMENTS,
	std::size({{ metadata_prefix }}_ARGUMENTS))
{{/if }}{{#if no_arguments }}	nullptr,
	0)
{{/if }})";

constexpr std::string_view manifest_template = R"(schema = 1
name = "{{ plugin_name }}"
version = "{{ plugin_version }}"
category = "{{ category }}"
license = "{{ plugin_license }}"
library = "{{ library_name }}"
languages = [{{ manifest_languages }}]
dependencies = [{{ manifest_dependencies }}]
cxx_standard = {{ cxx_standard }}
{{#if has_arguments }}
{{ argument_manifest_blocks }}{{/if }})";

constexpr std::string_view cmake_template = R"(cmake_minimum_required(VERSION 3.20)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    message(FATAL_ERROR "This plugin skeleton is a CMake subdirectory, not a standalone project yet. Add it from a Ramiris-aware parent CMake project.")
endif()

if(NOT COMMAND ramiris_add_plugin)
    message(FATAL_ERROR "This plugin skeleton must be built from a Ramiris-aware CMake project. Add it under plugins/{{ category }}/ in the Ramiris source tree, or include Ramiris before adding this directory.")
endif()

ramiris_add_plugin({{ cmake_target }}
    CATEGORY {{ category }}
    OUTPUT_NAME {{ library_name }}
    MANIFEST {{ manifest_file }}
    CXX_STANDARD {{ cxx_standard }}
    SOURCES {{ source_file }}
)
)";

constexpr std::string_view readme_template = R"(# {{ plugin_name }} Ramiris Plugin

Category: `{{ category }}`
Version: `{{ plugin_version }}`
License: `{{ plugin_license }}`
C++ standard: `C++{{ cxx_standard }}`

This plugin skeleton is generated for the current Ramiris plugin contract.

This directory is not a standalone CMake project yet. Add it from a CMake
project that already defines `ramiris_add_plugin`, for example from the Ramiris
source tree:

```cmake
add_subdirectory(path/to/{{ library_name }})
```

Install the built plugin after reviewing the code:

```bash
ramiris plugin install build/plugins/{{ category }}/{{ manifest_file }}
```

Use it from a project config:

```toml
[[commands]]
category = "{{ category }}"
plugin = "{{ plugin_name }}"
```
)";

struct category_contract {
	std::string_view category;
	std::string_view interface_header;
	std::string_view base_class;
};

constexpr category_contract category_contracts[] = {
	{"language", "language_plugin.hpp", "ILanguagePlugin"},
	{"build-system", "build_system_plugin.hpp", "IBuildSystemPlugin"},
	{"package-manager", "package_manager_plugin.hpp", "IPackageManagerPlugin"},
	{"project-type", "project_type_plugin.hpp", "IProjectTypePlugin"},
	{"quality", "quality_plugin.hpp", "IQualityPlugin"},
	{"ci", "ci_plugin.hpp", "ICIPlugin"},
	{"generator", "generator_plugin.hpp", "IGeneratorPlugin"},
	{"framework", "framework_plugin.hpp", "IFrameworkPlugin"},
	{"integration", "integration_plugin.hpp", "IIntegrationPlugin"},
	{"custom", "plugin_base.hpp", "IPlugin"},
};

std::string lower_ascii(std::string_view input)
{
	std::string lowered;
	lowered.reserve(input.size());
	for (unsigned char ch : input) {
		lowered.push_back(static_cast<char>(std::tolower(ch)));
	}
	return lowered;
}

std::string normalize_category(std::string_view raw)
{
	std::string normalized = lower_ascii(raw);
	for (char& ch : normalized) {
		if (ch == '_') {
			ch = '-';
		}
	}
	return normalized;
}

const category_contract& find_category_contract(std::string_view raw_category)
{
	const std::string category = normalize_category(raw_category);
	const auto match =
		std::ranges::find_if(category_contracts, [&](const category_contract& candidate) {
			return candidate.category == category;
		});
	if (match == std::end(category_contracts)) {
		throw std::runtime_error{"unsupported plugin category: " + category};
	}
	return *match;
}

bool is_safe_command_arg_name(std::string_view name) noexcept
{
	if (name.empty() || name == "." || name == "..") {
		return false;
	}
	for (char ch : name) {
		const bool is_lower = ch >= 'a' && ch <= 'z';
		const bool is_upper = ch >= 'A' && ch <= 'Z';
		const bool is_digit = ch >= '0' && ch <= '9';
		if (!is_lower && !is_upper && !is_digit && ch != '-' && ch != '_') {
			return false;
		}
	}
	return true;
}

std::string require_safe_segment(std::string_view value, std::string_view label)
{
	if (!is_safe_plugin_id_segment(value)) {
		throw std::runtime_error{std::string{label} +
		                         " must contain only letters, digits, '.', '_' or '-' and must not be '.' or '..'"};
	}
	return std::string{value};
}

std::string make_library_name(std::string_view name)
{
	std::string library;
	library.reserve(name.size());
	bool previous_underscore = false;
	for (unsigned char ch : name) {
		const bool is_letter = std::isalpha(ch) != 0;
		const bool is_digit  = std::isdigit(ch) != 0;
		if (is_letter || is_digit) {
			library.push_back(static_cast<char>(std::tolower(ch)));
			previous_underscore = false;
		} else if (!previous_underscore) {
			library.push_back('_');
			previous_underscore = true;
		}
	}

	while (!library.empty() && library.front() == '_') {
		library.erase(library.begin());
	}
	while (!library.empty() && library.back() == '_') {
		library.pop_back();
	}
	if (library.empty()) {
		library = "plugin";
	}
	if (std::isdigit(static_cast<unsigned char>(library.front())) != 0) {
		library.insert(0, "plugin_");
	}
	return library;
}

std::string make_metadata_prefix(std::string_view library_name)
{
	std::string prefix;
	prefix.reserve(library_name.size());
	for (unsigned char ch : library_name) {
		if (std::isalnum(ch) != 0) {
			prefix.push_back(static_cast<char>(std::toupper(ch)));
		} else {
			prefix.push_back('_');
		}
	}
	if (prefix.empty()) {
		prefix = "PLUGIN";
	}
	if (std::isdigit(static_cast<unsigned char>(prefix.front())) != 0) {
		prefix.insert(0, "PLUGIN_");
	}
	return prefix;
}

std::string make_class_name(std::string_view name)
{
	std::string class_name;
	bool capitalize_next = true;
	for (unsigned char ch : name) {
		if (std::isalnum(ch) == 0) {
			capitalize_next = true;
			continue;
		}

		if (capitalize_next) {
			class_name.push_back(static_cast<char>(std::toupper(ch)));
			capitalize_next = false;
		} else {
			class_name.push_back(static_cast<char>(ch));
		}
	}

	if (class_name.empty()) {
		class_name = "Generated";
	}
	if (std::isdigit(static_cast<unsigned char>(class_name.front())) != 0) {
		class_name.insert(0, "Generated");
	}
	class_name += "Plugin";
	return class_name;
}

std::string escape_cpp_string(std::string_view input)
{
	std::string escaped;
	escaped.reserve(input.size());
	for (char ch : input) {
		switch (ch) {
		case '\\': escaped += "\\\\"; break;
		case '"': escaped += "\\\""; break;
		case '\n': escaped += "\\n"; break;
		case '\r': escaped += "\\r"; break;
		case '\t': escaped += "\\t"; break;
		default: escaped.push_back(ch); break;
		}
	}
	return escaped;
}

std::string escape_toml_string(std::string_view input)
{
	return escape_cpp_string(input);
}

std::string quoted_cpp(std::string_view input)
{
	return "\"" + escape_cpp_string(input) + "\"";
}

std::string quoted_toml(std::string_view input)
{
	return "\"" + escape_toml_string(input) + "\"";
}

std::string optional_cpp_cstr(std::string_view input)
{
	if (input.empty()) {
		return "nullptr";
	}
	return quoted_cpp(input);
}

std::string join_manifest_strings(const std::vector<std::string>& values)
{
	std::string joined;
	for (std::size_t index = 0; index < values.size(); ++index) {
		if (index != 0) {
			joined += ", ";
		}
		joined += quoted_toml(values[index]);
	}
	return joined;
}

std::string make_cpp_cstr_array_values(const std::vector<std::string>& values)
{
	std::string output;
	for (const std::string& item : values) {
		output += "\t";
		output += quoted_cpp(item);
		output += ",\n";
	}
	return output;
}

std::string make_string_return_values(const std::vector<std::string>& values)
{
	std::string output;
	for (const std::string& item : values) {
		output += "\t\t\t";
		output += quoted_cpp(item);
		output += ",\n";
	}
	return output;
}

std::string make_argument_descriptors(
	const std::vector<generated_plugin_argument>& arguments)
{
	std::string output;
	for (const generated_plugin_argument& argument : arguments) {
		output += "\t{";
		output += quoted_cpp(argument.name);
		output += ", ";
		output += quoted_cpp(argument.type);
		output += ", ";
		output += argument.required ? "true" : "false";
		output += ", ";
		output += optional_cpp_cstr(argument.default_value);
		output += ", ";
		output += optional_cpp_cstr(argument.description);
		output += "},\n";
	}
	return output;
}

std::string command_arg_schema_literal(const generated_plugin_argument& argument)
{
	std::string literal = "ramiris::command_arg_schema{";
	literal += quoted_cpp(argument.name);
	literal += ", ";
	literal += quoted_cpp(argument.type);
	literal += ", ";
	literal += argument.required ? "true" : "false";
	literal += ", ";
	literal += quoted_cpp(argument.default_value);
	literal += ", ";
	literal += quoted_cpp(argument.description);
	literal += "}";
	return literal;
}

std::string make_argument_schema_return_values(
	const std::vector<generated_plugin_argument>& arguments)
{
	std::string output;
	for (const generated_plugin_argument& argument : arguments) {
		output += "\t\t\t";
		output += command_arg_schema_literal(argument);
		output += ",\n";
	}
	return output;
}

std::string make_argument_manifest_blocks(
	const std::vector<generated_plugin_argument>& arguments)
{
	std::string output;
	for (const generated_plugin_argument& argument : arguments) {
		output += "\n[[arguments]]\n";
		output += "name = ";
		output += quoted_toml(argument.name);
		output += "\n";
		output += "type = ";
		output += quoted_toml(argument.type);
		output += "\n";
		output += "required = ";
		output += argument.required ? "true" : "false";
		output += "\n";
		if (!argument.default_value.empty()) {
			output += "default = ";
			output += quoted_toml(argument.default_value);
			output += "\n";
		}
		if (!argument.description.empty()) {
			output += "description = ";
			output += quoted_toml(argument.description);
			output += "\n";
		}
	}
	return output;
}

std::string category_methods(std::string_view category,
                             std::string_view plugin_name)
{
	const std::string escaped_name = escape_cpp_string(plugin_name);
	if (category == "language") {
		return R"(
	std::string_view language_name() const override
	{
		return ")" + escaped_name + R"(";
	}

	void create_project(ramiris::project_context& ctx) override
	{
		ctx.create_directory("src");
	}
)";
	}
	if (category == "build-system") {
		return R"(
	void generate(ramiris::project_context& ctx) override
	{
		ctx.add_file_content("build-system.txt", "Generated by )" + escaped_name + R"( build-system plugin\n");
	}

	std::string_view build_command() const override
	{
		return {};
	}
)";
	}
	if (category == "package-manager") {
		return R"(
	void add_dependency(std::string_view name, std::string_view version) override
	{
		(void)name;
		(void)version;
	}

	void generate_manifest(ramiris::project_context& ctx) override
	{
		ctx.add_file_content("package-manager.txt", "Generated by )" + escaped_name + R"( package-manager plugin\n");
	}

	std::string install_command() const override
	{
		return {};
	}
)";
	}
	if (category == "project-type") {
		return R"(
	void generate_source(ramiris::project_context& ctx) override
	{
		ctx.create_directory("src");
		ctx.add_file_content("src/generated.txt", "Generated by )" + escaped_name + R"( project-type plugin\n");
	}
)";
	}
	if (category == "quality") {
		return R"(
	void setup(ramiris::project_context& ctx) override
	{
		ctx.add_file_content("quality.txt", "Generated by )" + escaped_name + R"( quality plugin\n");
	}

	std::string check_command() const override
	{
		return {};
	}
)";
	}
	if (category == "ci") {
		return R"(
	void generate_workflow(ramiris::project_context& ctx) override
	{
		ctx.add_file_content(".github/workflows/ci.yml", "name: Generated CI\n");
	}

	std::string_view provider_name() const override
	{
		return ")" + escaped_name + R"(";
	}
)";
	}
	if (category == "generator") {
		return R"(
	void generate(ramiris::project_context& ctx) override
	{
		ctx.add_file_content("generated.txt", "Generated by )" + escaped_name + R"( generator plugin\n");
	}

	std::string_view generator_name() const override
	{
		return ")" + escaped_name + R"(";
	}
)";
	}
	if (category == "framework") {
		return R"(
	std::string_view framework_name() const override
	{
		return ")" + escaped_name + R"(";
	}

	void setup_framework(ramiris::project_context& ctx) override
	{
		ctx.add_file_content("framework.txt", "Generated by )" + escaped_name + R"( framework plugin\n");
	}
)";
	}
	if (category == "integration") {
		return R"(
	std::string_view integration_name() const override
	{
		return ")" + escaped_name + R"(";
	}

	void setup_integration(ramiris::project_context& ctx) override
	{
		ctx.add_file_content("integration.txt", "Generated by )" + escaped_name + R"( integration plugin\n");
	}

	std::vector<std::string> get_config_files() const override
	{
		return {};
	}
)";
	}

	return R"(
	ramiris::p_category category() const override
	{
		return ramiris::p_category{ramiris::p_category::custom()};
	}

	void generate(ramiris::project_context& ctx) override
	{
		ctx.add_file_content("generated.txt", "Generated by )" + escaped_name + R"( custom plugin\n");
	}
)";
}

std::vector<std::string> normalized_languages(
	const plugin_generator_options& options)
{
	std::vector<std::string> languages = options.languages;
	if (languages.empty()) {
		languages.push_back("cpp");
	}
	std::set<std::string> seen;
	for (std::string& language : languages) {
		language = require_safe_segment(language, "language");
		if (!seen.insert(language).second) {
			throw std::runtime_error{"duplicate language in plugin skeleton: " + language};
		}
	}
	return languages;
}

std::vector<std::string> normalized_dependencies(
	const plugin_generator_options& options)
{
	std::vector<std::string> dependencies = options.dependencies;
	std::set<std::string> seen;
	for (std::string& dependency : dependencies) {
		if (!is_qualified_plugin_id(dependency)) {
			throw std::runtime_error{
				"plugin dependency must have format category/name: " + dependency};
		}
		const std::size_t slash = dependency.find('/');
		dependency = normalize_category(dependency.substr(0, slash)) + "/" +
		             std::string{dependency.substr(slash + 1)};
		if (!seen.insert(dependency).second) {
			throw std::runtime_error{"duplicate plugin dependency: " + dependency};
		}
	}
	return dependencies;
}

std::vector<generated_plugin_argument> normalized_arguments(
	const plugin_generator_options& options)
{
	std::vector<generated_plugin_argument> arguments = options.arguments;
	std::set<std::string> seen;
	for (generated_plugin_argument& argument : arguments) {
		if (!is_safe_command_arg_name(argument.name)) {
			throw std::runtime_error{
				"command argument names may contain only letters, digits, '_' or '-': " +
				argument.name};
		}
		if (!is_supported_command_arg_type(argument.type)) {
			throw std::runtime_error{"unsupported command argument type: " +
			                         argument.type};
		}
		if (argument.required && !argument.default_value.empty()) {
			throw std::runtime_error{"required command argument cannot have a default: " +
			                         argument.name};
		}
		if ((argument.type == "list" || argument.type == "map") &&
		    !argument.default_value.empty()) {
			throw std::runtime_error{"list/map command argument cannot have a string default: " +
			                         argument.name};
		}
		if (!seen.insert(argument.name).second) {
			throw std::runtime_error{"duplicate command argument: " + argument.name};
		}
	}
	return arguments;
}

template_engine::variables make_template_vars(
	const plugin_generator_options& options,
	const category_contract& contract,
	const std::string& category,
	const std::vector<std::string>& languages,
	const std::vector<std::string>& dependencies,
	const std::vector<generated_plugin_argument>& arguments)
{
	const std::string library_name = make_library_name(options.name);
	const std::string source_file  = library_name + "_plugin.cpp";
	const std::string manifest_file = library_name + ".ramiris-plugin.toml";
	const std::string class_name    = make_class_name(options.name);
	const std::string metadata_prefix = make_metadata_prefix(library_name);

	return template_engine::variables{
		{"plugin_name", value{options.name}},
		{"plugin_version", value{options.version}},
		{"plugin_license", value{options.license}},
		{"category", value{category}},
		{"cxx_standard", value{options.cxx_standard}},
		{"library_name", value{library_name}},
		{"source_file", value{source_file}},
		{"manifest_file", value{manifest_file}},
		{"class_name", value{class_name}},
		{"metadata_prefix", value{metadata_prefix}},
		{"interface_header", value{contract.interface_header}},
		{"base_class", value{contract.base_class}},
		{"cmake_target", value{"ramiris_plugin_" + library_name}},
		{"language_literals", value{make_cpp_cstr_array_values(languages)}},
		{"dependency_literals", value{make_cpp_cstr_array_values(dependencies)}},
		{"argument_descriptors", value{make_argument_descriptors(arguments)}},
		{"language_return_values", value{make_string_return_values(languages)}},
		{"dependency_return_values", value{make_string_return_values(dependencies)}},
		{"argument_schema_values", value{make_argument_schema_return_values(arguments)}},
		{"argument_manifest_blocks", value{make_argument_manifest_blocks(arguments)}},
		{"manifest_languages", value{join_manifest_strings(languages)}},
		{"manifest_dependencies", value{join_manifest_strings(dependencies)}},
		{"category_methods", value{category_methods(category, options.name)}},
		{"has_dependencies", value{!dependencies.empty()}},
		{"no_dependencies", value{dependencies.empty()}},
		{"has_arguments", value{!arguments.empty()}},
		{"no_arguments", value{arguments.empty()}},
	};
}

void validate_common_options(const plugin_generator_options& options)
{
	require_safe_segment(options.name, "plugin name");
	if (options.version.empty()) {
		throw std::runtime_error{"plugin version cannot be empty"};
	}
	if (options.license.empty()) {
		throw std::runtime_error{"plugin license cannot be empty"};
	}
	if (options.cxx_standard < 17 || options.cxx_standard > 26) {
		throw std::runtime_error{"plugin C++ standard must be between C++17 and C++26"};
	}
}

} // namespace

generated_plugin_argument parse_plugin_argument_spec(std::string_view spec,
                                                     bool required)
{
	const std::size_t equals = spec.find('=');
	const std::string_view head =
		equals == std::string_view::npos ? spec : spec.substr(0, equals);
	const std::string_view default_value =
		equals == std::string_view::npos ? std::string_view{} : spec.substr(equals + 1);
	const std::size_t colon = head.find(':');

	if (colon == std::string_view::npos || colon == 0 || colon + 1 >= head.size() ||
	    head.find(':', colon + 1) != std::string_view::npos) {
		throw std::runtime_error{"argument spec must have format name:type or name:type=default"};
	}

	generated_plugin_argument argument;
	argument.name          = std::string{head.substr(0, colon)};
	argument.type          = std::string{head.substr(colon + 1)};
	argument.required      = required;
	argument.default_value = std::string{default_value};
	argument.description   = "TODO: document " + argument.name;
	return argument;
}

void generate_plugin(const plugin_generator_options& options)
{
	validate_common_options(options);

	const std::string category = normalize_category(options.category);
	const category_contract& contract = find_category_contract(category);
	const std::vector<std::string> languages = normalized_languages(options);
	const std::vector<std::string> dependencies = normalized_dependencies(options);
	const std::vector<generated_plugin_argument> arguments =
		normalized_arguments(options);

	const template_engine::variables vars =
		make_template_vars(options, contract, category, languages, dependencies,
		                   arguments);

	const std::string library_name = vars.at("library_name").as_string();
	const std::string source_file  = vars.at("source_file").as_string();
	const std::string manifest_file = vars.at("manifest_file").as_string();

	std::filesystem::path output_dir = options.output_dir;
	if (output_dir.empty()) {
		output_dir = std::filesystem::current_path() / library_name;
	}

	project_context context;
	context.set_project_name(options.name);
	context.set_language(languages.front());
	context.set_output_dir(output_dir.string());
	context.set_overwrite_policy(
		options.overwrite ? project_context::file_overwrite_policy::overwrite_existing
		                  : project_context::file_overwrite_policy::fail_if_exists);
	context.add_file_content(source_file, template_engine::render(cpp_template, vars));
	context.add_file_content(manifest_file,
	                         template_engine::render(manifest_template, vars));
	context.add_file_content("CMakeLists.txt",
	                         template_engine::render(cmake_template, vars));
	context.add_file_content("README.md",
	                         template_engine::render(readme_template, vars));

	project_writer::write(context);
}

} // namespace ramiris
