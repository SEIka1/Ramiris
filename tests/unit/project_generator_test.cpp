#include <gtest/gtest.h>

#include "ramiris/gear/config-manager/project_config.hpp"
#include "ramiris/gear/core/generation/project_generator.hpp"

#include <chrono>
#include <filesystem>

namespace {

std::filesystem::path make_temp_directory()
{
	const auto stamp =
		std::chrono::steady_clock::now().time_since_epoch().count();
	const std::filesystem::path directory =
		std::filesystem::temp_directory_path() /
		("ramiris-project-generator-test-" + std::to_string(stamp));
	std::filesystem::create_directories(directory);
	return directory;
}

} // namespace

TEST(ProjectGenerator, RunsSelectedLanguagePlugin)
{
	ramiris::plugin_registry registry =
		ramiris::plugin_registry::load_from({RAMIRIS_TEST_PLUGIN_ROOT});

	const std::filesystem::path output_dir = make_temp_directory();
	ramiris::project_context context;
	context.set_project_name("demo");
	context.set_language("cpp");
	context.set_output_dir(output_dir.string());
	context.set_selected("language", "test-cpp-language");
	context.add_plugin_command("language", "test-cpp-language");

	ramiris::project_generator generator{registry};
	generator.generate(context);

	ASSERT_EQ(context.directories().size(), 1);
	EXPECT_EQ(context.directories().front(), "src");
	EXPECT_TRUE(context.get_variable("language_plugin_ran").as_boolean());

	std::filesystem::remove_all(output_dir);
}

TEST(ProjectGenerator, ReportsMissingLanguagePlugin)
{
	ramiris::plugin_registry registry =
		ramiris::plugin_registry::load_from({RAMIRIS_TEST_PLUGIN_ROOT});

	ramiris::project_context context;
	context.set_project_name("demo");
	context.set_language("rust");
	context.add_plugin_command("language", "missing-rust-language");

	ramiris::project_generator generator{registry};
	EXPECT_THROW(generator.generate(context), std::runtime_error);
}

TEST(ProjectGenerator, ReportsCommandArgTypeMismatch)
{
	ramiris::plugin_registry registry =
		ramiris::plugin_registry::load_from({RAMIRIS_BUILTIN_PLUGIN_ROOT});

	const std::filesystem::path output_dir = make_temp_directory();
	ramiris::project_context context;
	context.set_project_name("demo");
	context.set_language("cpp");
	context.set_output_dir(output_dir.string());
	context.add_plugin_command("language", "cpp");
	context.add_plugin_command("project-type", "console-app");
	context.add_plugin_command("build-system", "cmake", "generate",
	                           {{"standard", ramiris::value{"26"}}});

	ramiris::project_generator generator{registry};
	EXPECT_THROW(generator.generate(context), std::runtime_error);

	std::filesystem::remove_all(output_dir);
}

TEST(ProjectGenerator, AppliesSchemaDefaultsBeforePluginExecution)
{
	ramiris::plugin_registry registry =
		ramiris::plugin_registry::load_from({RAMIRIS_TEST_PLUGIN_ROOT});

	const std::filesystem::path output_dir = make_temp_directory();
	ramiris::project_context context;
	context.set_project_name("demo");
	context.set_language("cpp");
	context.set_output_dir(output_dir.string());
	context.add_plugin_command("generator", "test-generator");

	ramiris::project_generator generator{registry};
	generator.generate(context);

	EXPECT_EQ(context.get_variable("test_generator_label").as_string(), "from-schema");

	std::filesystem::remove_all(output_dir);
}

TEST(ProjectGenerator, ReportsDependencyOrderViolation)
{
	ramiris::plugin_registry registry =
		ramiris::plugin_registry::load_from({RAMIRIS_BUILTIN_PLUGIN_ROOT});

	const std::filesystem::path output_dir = make_temp_directory();
	ramiris::project_context context;
	context.set_project_name("demo");
	context.set_language("cpp");
	context.set_output_dir(output_dir.string());
	context.add_plugin_command("build-system", "cmake");
	context.add_plugin_command("language", "cpp");
	context.add_plugin_command("project-type", "console-app");

	ramiris::project_generator generator{registry};
	EXPECT_THROW(generator.generate(context), std::runtime_error);

	std::filesystem::remove_all(output_dir);
}

TEST(ProjectGenerator, RejectsUnsafeCMakeSourceArgument)
{
	ramiris::plugin_registry registry =
		ramiris::plugin_registry::load_from({RAMIRIS_BUILTIN_PLUGIN_ROOT});

	const std::filesystem::path output_dir = make_temp_directory();
	ramiris::project_context context;
	context.set_project_name("demo");
	context.set_language("cpp");
	context.set_output_dir(output_dir.string());
	context.add_plugin_command("language", "cpp");
	context.add_plugin_command("project-type", "console-app");
	context.add_plugin_command(
		"build-system", "cmake", "generate",
		{{"source", ramiris::value{"src/main.cpp)\nmessage(FATAL_ERROR injected)"}}});

	ramiris::project_generator generator{registry};
	EXPECT_THROW(generator.generate(context), std::runtime_error);

	std::filesystem::remove_all(output_dir);
}
