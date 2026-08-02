#include "ramiris/gear/core/interface/interfaces/language_plugin.hpp"
#include "ramiris/gear/core/interface/registration.hpp"

#include <iterator>

namespace {

inline constexpr const char* TEST_LANGUAGE_PLUGIN_LANGUAGES[] = {"cpp"};

class TestLanguagePlugin final : public ramiris::ILanguagePlugin {
public:
	std::string name() const override
	{
		return "test-cpp-language";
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
		create_project(ctx);
	}

	std::string_view language_name() const override
	{
		return "cpp";
	}

	void create_project(ramiris::project_context& ctx) override
	{
		ctx.create_directory("src");
		ctx.set_variable("language_plugin_ran", ramiris::value{true});
	}
};

} // namespace

RAMIRIS_PLUGIN_WITH_STATIC_METADATA(
	TestLanguagePlugin,
	"test-cpp-language",
	"0.1.0",
	"language",
	TEST_LANGUAGE_PLUGIN_LANGUAGES,
	std::size(TEST_LANGUAGE_PLUGIN_LANGUAGES),
	nullptr,
	0,
	nullptr,
	0)
