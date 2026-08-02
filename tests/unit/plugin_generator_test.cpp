#include <gtest/gtest.h>

#include "ramiris/plugin_generator/plugin_generator.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace {

std::filesystem::path make_temp_directory()
{
	const auto stamp =
		std::chrono::steady_clock::now().time_since_epoch().count();
	const std::filesystem::path directory =
		std::filesystem::temp_directory_path() /
		("ramiris-plugin-generator-test-" + std::to_string(stamp));
	std::filesystem::create_directories(directory);
	return directory;
}

std::string read_file(const std::filesystem::path& path)
{
	std::ifstream input{path};
	std::ostringstream content;
	content << input.rdbuf();
	return content.str();
}

} // namespace

TEST(PluginGenerator, ParsesArgumentSpecs)
{
	const ramiris::generated_plugin_argument optional =
		ramiris::parse_plugin_argument_spec("title:string=Notes", false);
	EXPECT_EQ(optional.name, "title");
	EXPECT_EQ(optional.type, "string");
	EXPECT_FALSE(optional.required);
	EXPECT_EQ(optional.default_value, "Notes");

	const ramiris::generated_plugin_argument required =
		ramiris::parse_plugin_argument_spec("path:string", true);
	EXPECT_EQ(required.name, "path");
	EXPECT_EQ(required.type, "string");
	EXPECT_TRUE(required.required);
	EXPECT_TRUE(required.default_value.empty());

	EXPECT_THROW(ramiris::parse_plugin_argument_spec("broken", false),
	             std::runtime_error);
}

TEST(PluginGenerator, GeneratesPluginSkeleton)
{
	const std::filesystem::path temp_dir = make_temp_directory();

	ramiris::plugin_generator_options options;
	options.name         = "notes";
	options.category     = "generator";
	options.output_dir   = temp_dir / "notes";
	options.dependencies = {"language/cpp"};
	options.arguments.push_back(
		ramiris::parse_plugin_argument_spec("title:string=Notes", false));
	options.arguments.push_back(
		ramiris::parse_plugin_argument_spec("path:string", true));

	ramiris::generate_plugin(options);

	const std::filesystem::path source = options.output_dir / "notes_plugin.cpp";
	const std::filesystem::path manifest =
		options.output_dir / "notes.ramiris-plugin.toml";
	const std::filesystem::path cmake = options.output_dir / "CMakeLists.txt";

	ASSERT_TRUE(std::filesystem::is_regular_file(source));
	ASSERT_TRUE(std::filesystem::is_regular_file(manifest));
	ASSERT_TRUE(std::filesystem::is_regular_file(cmake));
	ASSERT_TRUE(std::filesystem::is_regular_file(options.output_dir / "README.md"));

	const std::string source_content = read_file(source);
	EXPECT_NE(source_content.find("class NotesPlugin final"), std::string::npos);
	EXPECT_NE(source_content.find("RAMIRIS_PLUGIN_WITH_STATIC_METADATA"),
	          std::string::npos);
	EXPECT_NE(source_content.find("\"language/cpp\""), std::string::npos);
	EXPECT_NE(source_content.find("std::string_view generator_name() const override"),
	          std::string::npos);

	const std::string manifest_content = read_file(manifest);
	EXPECT_NE(manifest_content.find("category = \"generator\""), std::string::npos);
	EXPECT_NE(manifest_content.find("dependencies = [\"language/cpp\"]"),
	          std::string::npos);
	EXPECT_NE(manifest_content.find("name = \"title\""), std::string::npos);
	EXPECT_NE(manifest_content.find("required = true"), std::string::npos);

	const std::string cmake_content = read_file(cmake);
	EXPECT_NE(cmake_content.find("ramiris_add_plugin(ramiris_plugin_notes"),
	          std::string::npos);
	EXPECT_NE(cmake_content.find("OUTPUT_NAME notes"), std::string::npos);

	std::filesystem::remove_all(temp_dir);
}

TEST(PluginGenerator, RejectsInvalidDependencyIds)
{
	const std::filesystem::path temp_dir = make_temp_directory();

	ramiris::plugin_generator_options options;
	options.name         = "bad-dependency";
	options.output_dir   = temp_dir / "bad-dependency";
	options.dependencies = {"cmake"};

	EXPECT_THROW(ramiris::generate_plugin(options), std::runtime_error);
	EXPECT_FALSE(std::filesystem::exists(options.output_dir));

	std::filesystem::remove_all(temp_dir);
}

TEST(PluginGenerator, RejectsExistingFilesByDefault)
{
	const std::filesystem::path temp_dir = make_temp_directory();
	const std::filesystem::path output   = temp_dir / "existing";
	std::filesystem::create_directories(output);
	{
		std::ofstream existing{output / "existing_plugin.cpp"};
		existing << "existing\n";
	}

	ramiris::plugin_generator_options options;
	options.name       = "existing";
	options.output_dir = output;

	EXPECT_THROW(ramiris::generate_plugin(options), std::runtime_error);
	EXPECT_EQ(read_file(output / "existing_plugin.cpp"), "existing\n");

	std::filesystem::remove_all(temp_dir);
}
