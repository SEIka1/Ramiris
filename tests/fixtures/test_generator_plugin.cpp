#include "ramiris/gear/core/interface/interfaces/generator_plugin.hpp"
#include "ramiris/gear/core/interface/registration.hpp"

#include <iterator>

namespace {

inline constexpr const char* TEST_GENERATOR_PLUGIN_LANGUAGES[] = {"cpp"};
inline constexpr ramiris::plugin_argument_descriptor TEST_GENERATOR_PLUGIN_ARGUMENTS[] = {
	{"label", "string", false, "from-schema", "Test default label"},
};

class TestGeneratorPlugin final : public ramiris::IGeneratorPlugin {
public:
	std::string name() const override
	{
		return "test-generator";
	}

	std::string version() const override
	{
		return "0.1.0";
	}

	std::vector<std::string_view> languages() const override
	{
		return {"cpp"};
	}

	void generate(ramiris::project_context& ctx) override
	{
		ctx.set_variable("test_generator_label", ctx.get_command_arg("label"));
	}

	std::string_view generator_name() const override
	{
		return "test-generator";
	}
};

} // namespace

RAMIRIS_PLUGIN_WITH_STATIC_METADATA(
	TestGeneratorPlugin,
	"test-generator",
	"0.1.0",
	"generator",
	TEST_GENERATOR_PLUGIN_LANGUAGES,
	std::size(TEST_GENERATOR_PLUGIN_LANGUAGES),
	nullptr,
	0,
	TEST_GENERATOR_PLUGIN_ARGUMENTS,
	std::size(TEST_GENERATOR_PLUGIN_ARGUMENTS))
