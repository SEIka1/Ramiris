#include <gtest/gtest.h>

#include "ramiris/gear/template-engine/template_engine.hpp"

TEST(TemplateEngine, RendersVariablesConditionalsLoopsAndNestedAccess)
{
	ramiris::template_engine::variables vars;
	vars["project"] = ramiris::value{std::map<std::string, ramiris::value>{
		{"name", ramiris::value{"demo"}},
	}};
	vars["enabled"] = ramiris::value{true};
	vars["items"] = ramiris::value{std::vector<ramiris::value>{
		ramiris::value{"one"},
		ramiris::value{"two"},
	}};

	const std::string rendered = ramiris::template_engine::render(
		"{{ project.name }}\n"
		"{{#if enabled}}enabled\n{{/if}}"
		"{{#each items}}- {{this}}\n{{/each}}",
		vars);

	EXPECT_EQ(rendered, "demo\nenabled\n- one\n- two\n");
}
