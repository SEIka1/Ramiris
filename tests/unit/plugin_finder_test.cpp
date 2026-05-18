#include <gtest/gtest.h>

#include "ramiris/gear/core/rules/pfinder/plugin_finder.hpp"
#include "ramiris/plugin_layer/plugin_registry.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {

std::filesystem::path make_temp_directory()
{
	const auto stamp =
		std::chrono::steady_clock::now().time_since_epoch().count();
	const std::filesystem::path directory =
		std::filesystem::temp_directory_path() /
		("ramiris-plugin-finder-test-" + std::to_string(stamp));
	std::filesystem::create_directories(directory);
	return directory;
}

} // namespace

TEST(PluginFinder, DiscoversManifestBackedPluginModules)
{
	ramiris::plugin_finder finder{{RAMIRIS_TEST_PLUGIN_ROOT}};

	auto records = finder.scan();
	const auto record_it =
		std::ranges::find_if(records, [](const ramiris::plugin_record& record) {
			return record.info.name == "test-generator";
		});

	ASSERT_NE(record_it, records.end());
	const ramiris::plugin_record& record = *record_it;

	EXPECT_EQ(record.info.version, "0.1.0");
	EXPECT_EQ(record.info.category, "generator");
	EXPECT_EQ(record.info.id(), "generator/test-generator");
	ASSERT_EQ(record.info.languages.size(), 1);
	EXPECT_EQ(record.info.languages.front(), "cpp");
	EXPECT_TRUE(record.info.dependencies.empty());
	EXPECT_EQ(record.info.cxx_standard, ramiris::RAMIRIS_PLUGIN_CXX_STANDARD);

	ramiris::plugin_instance plugin = record.create_instance();
	ASSERT_NE(plugin, nullptr);
	EXPECT_EQ(plugin->name(), "test-generator");
	EXPECT_EQ(plugin->category().to_string(), std::string_view{"generator"});
}

TEST(PluginRegistry, FiltersDiscoveredPlugins)
{
	ramiris::plugin_registry registry =
		ramiris::plugin_registry::load_from({RAMIRIS_TEST_PLUGIN_ROOT});

	const ramiris::plugin_record* record = registry.find("test-generator");
	ASSERT_NE(record, nullptr);
	EXPECT_EQ(record->info.category, "generator");

	const ramiris::plugin_record* by_id = registry.find_by_id("generator/test-generator");
	ASSERT_NE(by_id, nullptr);
	EXPECT_EQ(by_id->info.name, "test-generator");

	const auto generators = registry.by_category("generator");
	ASSERT_EQ(generators.size(), 1);
	EXPECT_EQ(generators.front()->info.name, "test-generator");

	const auto cpp_plugins = registry.supporting_language("cpp");
	const auto cpp_plugin_it =
		std::ranges::find_if(cpp_plugins, [](const ramiris::plugin_record* plugin) {
			return plugin->info.name == "test-generator";
	});
	EXPECT_NE(cpp_plugin_it, cpp_plugins.end());
}

TEST(PluginRegistry, RejectsDuplicatePluginIds)
{
	ramiris::plugin_record first;
	first.info.name     = "duplicate";
	first.info.category = "generator";
	first.info.version  = "0.1.0";

	ramiris::plugin_record second;
	second.info.name     = "duplicate";
	second.info.category = "generator";
	second.info.version  = "0.2.0";

	std::vector<ramiris::plugin_record> records;
	records.push_back(std::move(first));
	records.push_back(std::move(second));

	EXPECT_THROW(ramiris::plugin_registry{std::move(records)}, std::runtime_error);
}

TEST(PluginFinder, DiagnosticsSkipInvalidPluginManifests)
{
	const std::filesystem::path temp_dir = make_temp_directory();
	const std::filesystem::path invalid_plugin =
		temp_dir / "broken.ramiris-plugin.toml";
	{
		std::ofstream file{invalid_plugin};
		file << "name = \"broken\"\n"
		        "category = \"generator\"\n"
		        "library = \"missing\"\n";
	}

	ramiris::plugin_finder finder{{temp_dir}};
	ramiris::plugin_scan_result result = finder.scan_with_diagnostics();

	EXPECT_TRUE(result.records.empty());
	ASSERT_EQ(result.diagnostics.size(), 1);
	EXPECT_EQ(result.diagnostics.front().path, invalid_plugin);
	EXPECT_FALSE(result.diagnostics.front().message.empty());

	std::filesystem::remove_all(temp_dir);
}
