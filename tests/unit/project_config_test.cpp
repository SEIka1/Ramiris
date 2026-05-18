#include <gtest/gtest.h>

#include "ramiris/gear/config-manager/project_config.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>

namespace {

std::filesystem::path write_temp_config(std::string_view content)
{
	const auto stamp =
		std::chrono::steady_clock::now().time_since_epoch().count();
	const std::filesystem::path directory =
		std::filesystem::temp_directory_path() /
		("ramiris-config-test-" + std::to_string(stamp));
	std::filesystem::create_directories(directory);

	const std::filesystem::path path = directory / ".ramiris.toml";
	std::ofstream file{path};
	file << content;
	return path;
}

} // namespace

TEST(ProjectConfig, LoadsTomlAndBuildsProjectContext)
{
	const std::filesystem::path config_path = write_temp_config(R"toml(
name = "demo"
version = "1.2.3"
language = "cpp"
build = "cmake"
type = "console-app"
path = "out/demo"
overwrite = true
dependencies = [
  "fmt",
  { name = "boost", version = "1.85.0", package_manager = "vcpkg" }
]

[plugins]
generator = "compile-commands"
quality = "clang-tidy"

[[commands]]
category = "language"
plugin = "cpp"

[[commands]]
category = "project-type"
plugin = "console-app"
[commands.args]
entrypoint = "src/app.cpp"
message = "Configured by TOML"

[[commands]]
category = "build-system"
plugin = "cmake"
[commands.args]
source = "src/app.cpp"
standard = 26
target = "demo_cli"

[variables]
namespace = "demo"
use_tests = true
answer = 42
)toml");

	const ramiris::project_config config = ramiris::load_project_config(config_path);
	EXPECT_EQ(config.name, "demo");
	EXPECT_EQ(config.version, "1.2.3");
	EXPECT_EQ(config.language, "cpp");
	EXPECT_EQ(config.build_system, "cmake");
	EXPECT_EQ(config.project_type, "console-app");
	EXPECT_EQ(config.output_path, std::filesystem::path{"out/demo"});
	EXPECT_TRUE(config.overwrite);
	ASSERT_EQ(config.dependencies.size(), 2);
	EXPECT_EQ(config.dependencies[0].name, "fmt");
	EXPECT_EQ(config.dependencies[1].name, "boost");
	EXPECT_EQ(config.dependencies[1].version, "1.85.0");
	EXPECT_EQ(config.dependencies[1].package_manager, "vcpkg");
	EXPECT_EQ(config.plugins.at("generator"), "compile-commands");
	ASSERT_EQ(config.commands.size(), 3);
	EXPECT_EQ(config.commands[0].category, "language");
	EXPECT_EQ(config.commands[0].plugin, "cpp");
	EXPECT_EQ(config.commands[1].args.at("entrypoint").as_string(), "src/app.cpp");
	EXPECT_EQ(config.commands[1].args.at("message").as_string(), "Configured by TOML");
	EXPECT_EQ(config.commands[2].args.at("standard").as_integer(), 26);
	EXPECT_EQ(config.variables.at("namespace").as_string(), "demo");
	EXPECT_TRUE(config.variables.at("use_tests").as_boolean());
	EXPECT_EQ(config.variables.at("answer").as_integer(), 42);

	const ramiris::project_context context = ramiris::to_project_context(config);
	EXPECT_EQ(context.project_name(), "demo");
	EXPECT_EQ(context.project_version(), "1.2.3");
	EXPECT_EQ(context.output_dir(), "out/demo");
	EXPECT_TRUE(context.overwrite_existing_files());
	EXPECT_EQ(context.language(), "cpp");
	EXPECT_EQ(context.get_selected("build-system"), "cmake");
	EXPECT_EQ(context.get_selected("project-type"), "console-app");
	EXPECT_EQ(context.get_selected("quality"), "clang-tidy");
	ASSERT_EQ(context.plugin_commands().size(), 3);
	EXPECT_EQ(context.plugin_commands()[1].category, "project-type");
	EXPECT_EQ(context.plugin_commands()[1].plugin, "console-app");
	EXPECT_EQ(context.plugin_commands()[1].args.at("entrypoint").as_string(),
	          "src/app.cpp");
	EXPECT_EQ(context.plugin_commands()[2].args.at("target").as_string(), "demo_cli");
	ASSERT_EQ(context.dependencies().size(), 2);
	EXPECT_EQ(context.dependencies()[1].name, "boost");
	EXPECT_TRUE(context.get_variable("use_tests").as_boolean());

	std::filesystem::remove_all(config_path.parent_path());
}

TEST(ProjectConfig, BuildsDefaultPluginCommandsWhenCommandsAreOmitted)
{
	const std::filesystem::path config_path = write_temp_config(R"toml(
name = "demo"
language = "cpp"
build = "cmake"
type = "console-app"
)toml");

	const ramiris::project_config config = ramiris::load_project_config(config_path);
	const ramiris::project_context context = ramiris::to_project_context(config);

	ASSERT_EQ(context.plugin_commands().size(), 3);
	EXPECT_EQ(context.plugin_commands()[0].category, "language");
	EXPECT_EQ(context.plugin_commands()[0].plugin, "cpp");
	EXPECT_EQ(context.plugin_commands()[1].category, "project-type");
	EXPECT_EQ(context.plugin_commands()[1].plugin, "console-app");
	EXPECT_EQ(context.plugin_commands()[2].category, "build-system");
	EXPECT_EQ(context.plugin_commands()[2].plugin, "cmake");

	std::filesystem::remove_all(config_path.parent_path());
}

TEST(ProjectConfig, RequiresProjectName)
{
	const std::filesystem::path config_path = write_temp_config(R"toml(
language = "cpp"
)toml");

	EXPECT_THROW((void)ramiris::load_project_config(config_path), std::runtime_error);
	std::filesystem::remove_all(config_path.parent_path());
}
