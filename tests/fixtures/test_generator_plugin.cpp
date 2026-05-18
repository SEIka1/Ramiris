#include "ramiris/gear/core/interface/interfaces/generator_plugin.hpp"
#include "ramiris/gear/core/interface/registration.hpp"

namespace {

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

	void generate(ramiris::project_context&) override
	{
	}

	std::string_view generator_name() const override
	{
		return "test-generator";
	}
};

} // namespace

RAMIRIS_PLUGIN_WITH_METADATA(TestGeneratorPlugin, "test-generator", "0.1.0",
                             "generator", "cpp")
