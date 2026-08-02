#include "ramiris/gear/core/interface/interfaces/build_system_plugin.hpp"
#include "ramiris/gear/core/interface/registration.hpp"

#include <cctype>
#include <filesystem>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

inline constexpr const char* CMAKE_BUILD_PLUGIN_LANGUAGES[] = {"cpp"};
inline constexpr const char* CMAKE_BUILD_PLUGIN_DEPENDENCIES[] = {
	"project-type/console-app"};
inline constexpr ramiris::plugin_argument_descriptor CMAKE_BUILD_PLUGIN_ARGUMENTS[] = {
	{"target", "string", false, nullptr, "CMake target name"},
	{"source", "string", false, "src/main.cpp",
	 "C++ source file passed to add_executable"},
	{"standard", "integer", false, "26", "C++ standard between 17 and 26"},
};

std::string cmake_identifier(std::string_view value)
{
	std::string identifier;
	for (const unsigned char ch : value) {
		if (std::isalnum(ch) || ch == '_') {
			identifier += static_cast<char>(ch);
		} else if (ch == '-' || ch == ' ') {
			identifier += '_';
		}
	}

	if (identifier.empty()) {
		identifier = "ramiris_app";
	}
	if (std::isdigit(static_cast<unsigned char>(identifier.front()))) {
		identifier.insert(identifier.begin(), '_');
	}

	return identifier;
}

bool is_safe_cmake_path_char(unsigned char ch)
{
	return std::isalnum(ch) || ch == '_' || ch == '-' || ch == '.' || ch == '/';
}

std::string cmake_relative_source_path(std::string_view value)
{
	const std::filesystem::path path{value};
	if (path.empty() || path.is_absolute()) {
		throw std::runtime_error{"CMake source path must be relative"};
	}

	const std::filesystem::path normalized = path.lexically_normal();
	for (const std::filesystem::path& part : normalized) {
		if (part == "..") {
			throw std::runtime_error{"CMake source path cannot leave project directory"};
		}
	}

	const std::string source = normalized.generic_string();
	if (source.empty() || source == ".") {
		throw std::runtime_error{"CMake source path must name a source file"};
	}
	for (const unsigned char ch : source) {
		if (!is_safe_cmake_path_char(ch)) {
			throw std::runtime_error{
				"CMake source path contains unsupported characters"};
		}
	}

	return source;
}

std::string cmake_project_version(std::string_view value)
{
	if (value.empty()) {
		throw std::runtime_error{"CMake project version cannot be empty"};
	}

	bool previous_dot = true;
	for (const unsigned char ch : value) {
		if (std::isdigit(ch)) {
			previous_dot = false;
			continue;
		}
		if (ch == '.' && !previous_dot) {
			previous_dot = true;
			continue;
		}
		throw std::runtime_error{
			"CMake project version must be a numeric dotted version"};
	}
	if (previous_dot) {
		throw std::runtime_error{
			"CMake project version must not end with a dot"};
	}

	return std::string{value};
}

std::string command_string_arg(const ramiris::project_context& ctx,
                               std::string_view key,
                               std::string fallback)
{
	const ramiris::value* arg = ctx.try_command_arg(key);
	if (arg == nullptr || arg->is_empty()) {
		return fallback;
	}
	if (!arg->is_string()) {
		throw std::runtime_error{"command arg '" + std::string{key} +
		                         "' must be a string"};
	}
	return arg->as_string();
}

int command_integer_arg(const ramiris::project_context& ctx,
                        std::string_view key,
                        int fallback)
{
	const ramiris::value* arg = ctx.try_command_arg(key);
	if (arg == nullptr || arg->is_empty()) {
		return fallback;
	}
	if (!arg->is_integer()) {
		throw std::runtime_error{"command arg '" + std::string{key} +
		                         "' must be an integer"};
	}
	return static_cast<int>(arg->as_integer());
}

class CMakeBuildPlugin final : public ramiris::IBuildSystemPlugin {
public:
	std::string name() const override
	{
		return "cmake";
	}

	std::string version() const override
	{
		return "0.1.0";
	}

	std::vector<std::string_view> languages() const override
	{
		return {"cpp"};
	}

	std::vector<std::string> dependencies() const override
	{
		return {"project-type/console-app"};
	}

	std::vector<ramiris::command_arg_schema> command_args() const override
	{
		return {
			ramiris::command_arg_schema{
				"target",
				"string",
				false,
				{},
				"CMake target name",
			},
			ramiris::command_arg_schema{
				"source",
				"string",
				false,
				"src/main.cpp",
				"C++ source file passed to add_executable",
			},
			ramiris::command_arg_schema{
				"standard",
				"integer",
				false,
				"26",
				"C++ standard between 17 and 26",
			},
		};
	}

	void generate(ramiris::project_context& ctx) override
	{
		const std::string target = cmake_identifier(
			command_string_arg(ctx, "target", ctx.project_name()));
		const std::string version = cmake_project_version(
			ctx.project_version().empty() ? std::string_view{"0.1.0"}
			                              : std::string_view{ctx.project_version()});
		const std::string source = cmake_relative_source_path(
			command_string_arg(ctx, "source", "src/main.cpp"));
		const int standard = command_integer_arg(ctx, "standard", 26);
		if (standard < 17 || standard > 26) {
			throw std::runtime_error{"CMake plugin supports C++ standard 17..26"};
		}

		ctx.add_file_content("CMakeLists.txt",
		                     "cmake_minimum_required(VERSION 3.20)\n\n"
		                     "project(" + target + " VERSION " + version +
		                         " LANGUAGES CXX)\n\n"
		                     "add_executable(" + target + " " + source + ")\n"
		                     "set_target_properties(" + target + " PROPERTIES\n"
		                     "\tCXX_STANDARD " + std::to_string(standard) + "\n"
		                     "\tCXX_STANDARD_REQUIRED YES\n"
		                     "\tCXX_EXTENSIONS NO\n"
		                     ")\n"
		                     "target_compile_options(" + target + " PRIVATE\n"
		                     "\t$<$<COMPILE_LANG_AND_ID:CXX,GNU,Clang,AppleClang>:-std=c++" +
		                         std::to_string(standard) + ">\n"
		                     ")\n");
	}

	std::string_view build_command() const override
	{
		return "cmake --build build";
	}

	std::string clean_command() const override
	{
		return "cmake --build build --target clean";
	}
};

} // namespace

RAMIRIS_PLUGIN_WITH_STATIC_METADATA(
	CMakeBuildPlugin,
	"cmake",
	"0.1.0",
	"build-system",
	CMAKE_BUILD_PLUGIN_LANGUAGES,
	std::size(CMAKE_BUILD_PLUGIN_LANGUAGES),
	CMAKE_BUILD_PLUGIN_DEPENDENCIES,
	std::size(CMAKE_BUILD_PLUGIN_DEPENDENCIES),
	CMAKE_BUILD_PLUGIN_ARGUMENTS,
	std::size(CMAKE_BUILD_PLUGIN_ARGUMENTS))
