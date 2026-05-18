#include <gtest/gtest.h>

#include "ramiris/gear/core/rules/dependency_controller/dependency_controller.hpp"

#include <string>
#include <vector>

namespace {

ramiris::plugin_record make_record(std::string category,
                                   std::string name,
                                   std::vector<std::string> dependencies = {})
{
	ramiris::plugin_record record;
	record.info.category     = std::move(category);
	record.info.name         = std::move(name);
	record.info.dependencies = std::move(dependencies);
	return record;
}

} // namespace

TEST(DependencyController, SortsDependenciesBeforeDependents)
{
	std::vector<ramiris::plugin_record> plugins;
	plugins.push_back(make_record("project-type", "app", {"language/cpp"}));
	plugins.push_back(make_record("language", "cpp", {"generator/core"}));
	plugins.push_back(make_record("generator", "core"));

	const auto sorted = ramiris::dependency_controller::sort(plugins);

	ASSERT_EQ(sorted.size(), 3);
	EXPECT_EQ(sorted[0]->info.id(), "generator/core");
	EXPECT_EQ(sorted[1]->info.id(), "language/cpp");
	EXPECT_EQ(sorted[2]->info.name, "app");
}

TEST(DependencyController, ReportsMissingDependencies)
{
	std::vector<ramiris::plugin_record> plugins;
	plugins.push_back(make_record("project-type", "app", {"language/missing"}));

	EXPECT_THROW((void)ramiris::dependency_controller::sort(plugins),
	             std::runtime_error);
}

TEST(DependencyController, ReportsCycles)
{
	std::vector<ramiris::plugin_record> plugins;
	plugins.push_back(make_record("custom", "a", {"custom/b"}));
	plugins.push_back(make_record("custom", "b", {"custom/c"}));
	plugins.push_back(make_record("custom", "c", {"custom/a"}));

	EXPECT_THROW((void)ramiris::dependency_controller::sort(plugins),
	             std::runtime_error);
}

TEST(DependencyController, RejectsUnqualifiedDependencies)
{
	std::vector<ramiris::plugin_record> plugins;
	plugins.push_back(make_record("project-type", "app", {"language"}));

	EXPECT_THROW((void)ramiris::dependency_controller::sort(plugins),
	             std::runtime_error);
}
