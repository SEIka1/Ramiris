#include "ramiris/gear/core/interface/interfaces/quality_plugin.hpp"
#include "ramiris/gear/core/interface/registration.hpp"

#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

inline constexpr const char* CLANG_FORMAT_PLUGIN_LANGUAGES[] = {"cpp"};
inline constexpr ramiris::plugin_argument_descriptor CLANG_FORMAT_PLUGIN_ARGUMENTS[] = {
	{"style", "string", false, "LLVM", "Base clang-format style"},
};

std::string command_string_arg(const ramiris::project_context& ctx,
                               std::string_view key,
                               std::string fallback)
{
	const ramiris::value* arg = ctx.try_command_arg(key);
	if (arg == nullptr || arg->is_empty()) {
		return fallback;
	}
	if (!arg->is_string()) {
		throw std::runtime_error{"command arg '" + std::string{key} +
		                         "' must be a string"};
	}
	return arg->as_string();
}

class ClangFormatPlugin final : public ramiris::IQualityPlugin {
public:
	std::string name() const override
	{
		return "clang-format";
	}

	std::string version() const override
	{
		return "0.1.0";
	}

	std::vector<std::string_view> languages() const override
	{
		return {"cpp"};
	}

	std::vector<ramiris::command_arg_schema> command_args() const override
	{
		return {
			ramiris::command_arg_schema{
				"style",
				"string",
				false,
				"LLVM",
				"Base clang-format style",
			},
		};
	}

	void setup(ramiris::project_context& ctx) override
	{
		const std::string style = command_string_arg(ctx, "style", "LLVM");
		ctx.add_file_content(
			".clang-format",
			"BasedOnStyle: " + style + "\n"
			"IndentWidth: 4\n"
			"UseTab: Never\n"
			"ColumnLimit: 100\n");
	}

	std::string check_command() const override
	{
		return "clang-format --dry-run --Werror";
	}

	std::string format_command() const override
	{
		return "clang-format -i";
	}
};

} // namespace

RAMIRIS_PLUGIN_WITH_STATIC_METADATA(
	ClangFormatPlugin,
	"clang-format",
	"0.1.0",
	"quality",
	CLANG_FORMAT_PLUGIN_LANGUAGES,
	std::size(CLANG_FORMAT_PLUGIN_LANGUAGES),
	nullptr,
	0,
	CLANG_FORMAT_PLUGIN_ARGUMENTS,
	std::size(CLANG_FORMAT_PLUGIN_ARGUMENTS))
