#include <gtest/gtest.h>

#include "ramiris/gear/core/generation/project_writer.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {

std::filesystem::path make_temp_directory()
{
	const auto stamp =
		std::chrono::steady_clock::now().time_since_epoch().count();
	const std::filesystem::path directory =
		std::filesystem::temp_directory_path() /
		("ramiris-project-writer-test-" + std::to_string(stamp));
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

TEST(ProjectWriter, RejectsExistingFilesByDefault)
{
	const std::filesystem::path output_dir = make_temp_directory();
	const std::filesystem::path readme     = output_dir / "README.md";
	{
		std::ofstream existing{readme};
		existing << "existing\n";
	}

	ramiris::project_context context;
	context.set_output_dir(output_dir.string());
	context.add_file_content("README.md", "generated\n");

	EXPECT_THROW(ramiris::project_writer::write(context), std::runtime_error);
	EXPECT_EQ(read_file(readme), "existing\n");

	std::filesystem::remove_all(output_dir);
}

TEST(ProjectWriter, OverwritesExistingFilesWhenPolicyAllowsIt)
{
	const std::filesystem::path output_dir = make_temp_directory();
	const std::filesystem::path readme     = output_dir / "README.md";
	{
		std::ofstream existing{readme};
		existing << "existing\n";
	}

	ramiris::project_context context;
	context.set_output_dir(output_dir.string());
	context.set_overwrite_policy(
		ramiris::project_context::file_overwrite_policy::overwrite_existing);
	context.add_file_content("README.md", "generated\n");

	ramiris::project_writer::write(context);
	EXPECT_EQ(read_file(readme), "generated\n");

	std::filesystem::remove_all(output_dir);
}

TEST(ProjectWriter, RendersTemplatesWithProjectAndFileVariables)
{
	const std::filesystem::path temp_dir      = make_temp_directory();
	const std::filesystem::path output_dir    = temp_dir / "out";
	const std::filesystem::path template_root = temp_dir / "templates";
	std::filesystem::create_directories(template_root / "cpp");
	{
		std::ofstream tpl{template_root / "cpp" / "README.md.tpl"};
		tpl << "# {{ project.name }}\n\n{{ body }}\n";
	}

	ramiris::project_context context;
	context.set_project_name("demo");
	context.set_language("cpp");
	context.set_output_dir(output_dir.string());
	context.set_template_root(template_root.string());
	context.add_file_with_vars("README.md", "README.md.tpl",
	                           {{"body", ramiris::value{"Generated from template."}}});

	ramiris::project_writer::write(context);

	EXPECT_EQ(read_file(output_dir / "README.md"),
	          "# demo\n\nGenerated from template.\n");

	std::filesystem::remove_all(temp_dir);
}

TEST(ProjectWriter, RejectsSymlinkFileTargetsEvenWhenOverwriteIsEnabled)
{
	const std::filesystem::path temp_dir   = make_temp_directory();
	const std::filesystem::path output_dir = temp_dir / "out";
	const std::filesystem::path victim     = temp_dir / "victim.txt";
	const std::filesystem::path link       = output_dir / "README.md";
	std::filesystem::create_directories(output_dir);
	{
		std::ofstream existing{victim};
		existing << "victim\n";
	}

	std::error_code ec;
	std::filesystem::create_symlink(victim, link, ec);
	if (ec) {
		std::filesystem::remove_all(temp_dir);
		GTEST_SKIP() << "symlinks are not available in this environment";
	}

	ramiris::project_context context;
	context.set_output_dir(output_dir.string());
	context.set_overwrite_policy(
		ramiris::project_context::file_overwrite_policy::overwrite_existing);
	context.add_file_content("README.md", "generated\n");

	EXPECT_THROW(ramiris::project_writer::write(context), std::runtime_error);
	EXPECT_EQ(read_file(victim), "victim\n");

	std::filesystem::remove_all(temp_dir);
}

TEST(ProjectWriter, RejectsSymlinksInGeneratedDirectoryPaths)
{
	const std::filesystem::path temp_dir   = make_temp_directory();
	const std::filesystem::path output_dir = temp_dir / "out";
	const std::filesystem::path external   = temp_dir / "external";
	const std::filesystem::path link       = output_dir / "src";
	std::filesystem::create_directories(output_dir);
	std::filesystem::create_directories(external);

	std::error_code ec;
	std::filesystem::create_directory_symlink(external, link, ec);
	if (ec) {
		std::filesystem::remove_all(temp_dir);
		GTEST_SKIP() << "directory symlinks are not available in this environment";
	}

	ramiris::project_context context;
	context.set_output_dir(output_dir.string());
	context.set_overwrite_policy(
		ramiris::project_context::file_overwrite_policy::overwrite_existing);
	context.add_file_content("src/main.cpp", "generated\n");

	EXPECT_THROW(ramiris::project_writer::write(context), std::runtime_error);
	EXPECT_FALSE(std::filesystem::exists(external / "main.cpp"));

	std::filesystem::remove_all(temp_dir);
}
