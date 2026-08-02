#include "ramiris/gear/core/interface/interfaces/language_plugin.hpp"
#include "ramiris/gear/core/interface/registration.hpp"

#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

inline constexpr const char* CPP_LANGUAGE_PLUGIN_LANGUAGES[] = {"cpp"};
inline constexpr ramiris::plugin_argument_descriptor CPP_LANGUAGE_PLUGIN_ARGUMENTS[] = {
	{"source_dir", "string", false, "src", "Directory for C++ source files"},
};

std::string command_string_arg(const ramiris::project_context& ctx,
                               std::string_view key,
                               std::string fallback)
{
	const ramiris::value* arg = ctx.try_command_arg(key);
	if(arg == nullptr || arg->is_empty()) {
		return fallback;
	}
	if(!arg->is_string()) {
		throw std::runtime_error{"command arg '" + std::string{key} +
		                         "' must be a string"};
	}
	return arg->as_string();
}

class CppLanguagePlugin final : public ramiris::ILanguagePlugin {
public:
	std::string name() const override
	{
		return "cpp";
	}

	std::string version() const override
	{
		return "0.1.0";
	}

	std::vector<std::string_view> languages() const override
	{
		return {"cpp"};
	}

	std::vector<std::string> dependencies() const override
	{
		return {};
	}

	std::vector<ramiris::command_arg_schema> command_args() const override
	{
		return {
			ramiris::command_arg_schema{
				"source_dir",
				"string",
				false,
				"src",
				"Directory for C++ source files",
			},
		};
	}

	std::string_view language_name() const override
	{
		return "cpp";
	}

	void create_project(ramiris::project_context& ctx) override
	{
		ctx.create_directory(command_string_arg(ctx, "source_dir", "src"));
		ctx.set_variable("language", ramiris::value{"cpp"});
	}
};
} // namespace

RAMIRIS_PLUGIN_WITH_STATIC_METADATA(
	CppLanguagePlugin,
	"cpp",
	"0.1.0",
	"language",
	CPP_LANGUAGE_PLUGIN_LANGUAGES,
	std::size(CPP_LANGUAGE_PLUGIN_LANGUAGES),
	nullptr,
	0,
	CPP_LANGUAGE_PLUGIN_ARGUMENTS,
	std::size(CPP_LANGUAGE_PLUGIN_ARGUMENTS))
