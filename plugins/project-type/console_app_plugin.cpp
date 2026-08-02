#include "ramiris/gear/core/interface/interfaces/project_type_plugin.hpp"
#include "ramiris/gear/core/interface/registration.hpp"

#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

inline constexpr const char* CONSOLE_APP_PLUGIN_LANGUAGES[] = {"cpp"};
inline constexpr const char* CONSOLE_APP_PLUGIN_DEPENDENCIES[] = {"language/cpp"};
inline constexpr ramiris::plugin_argument_descriptor CONSOLE_APP_PLUGIN_ARGUMENTS[] = {
	{"entrypoint", "string", false, "src/main.cpp", "Generated C++ entrypoint path"},
	{"message", "string", false, nullptr,
	 "Message printed by the generated console application"},
};

std::string escape_cpp_string(std::string_view value)
{
	std::string escaped;
	for (const char ch : value) {
		switch (ch) {
		case '\\': escaped += "\\\\"; break;
		case '"': escaped += "\\\""; break;
		case '\n': escaped += "\\n"; break;
		case '\r': escaped += "\\r"; break;
		case '\t': escaped += "\\t"; break;
		default: escaped += ch; break;
		}
	}
	return escaped;
}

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

class ConsoleAppPlugin final : public ramiris::IProjectTypePlugin {
public:
	std::string name() const override
	{
		return "console-app";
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
		return {"language/cpp"};
	}

	std::vector<ramiris::command_arg_schema> command_args() const override
	{
		return {
			ramiris::command_arg_schema{
				"entrypoint",
				"string",
				false,
				"src/main.cpp",
				"Generated C++ entrypoint path",
			},
			ramiris::command_arg_schema{
				"message",
				"string",
				false,
				{},
				"Message printed by the generated console application",
			},
		};
	}

	void generate_source(ramiris::project_context& ctx) override
	{
		const std::string project_name = ctx.project_name().empty()
			? std::string{"ramiris_app"}
			: ctx.project_name();
		const std::string entrypoint =
			command_string_arg(ctx, "entrypoint", "src/main.cpp");
		const std::string message =
			command_string_arg(ctx, "message", "Hello from " + project_name);

		ctx.add_file_content(entrypoint,
		                     "#include <iostream>\n\n"
		                     "int main()\n"
		                     "{\n"
		                     "\tstd::cout << \"" + escape_cpp_string(message) +
		                         "\\n\";\n"
		                     "\treturn 0;\n"
		                     "}\n");
	}
};

} // namespace

RAMIRIS_PLUGIN_WITH_STATIC_METADATA(
	ConsoleAppPlugin,
	"console-app",
	"0.1.0",
	"project-type",
	CONSOLE_APP_PLUGIN_LANGUAGES,
	std::size(CONSOLE_APP_PLUGIN_LANGUAGES),
	CONSOLE_APP_PLUGIN_DEPENDENCIES,
	std::size(CONSOLE_APP_PLUGIN_DEPENDENCIES),
	CONSOLE_APP_PLUGIN_ARGUMENTS,
	std::size(CONSOLE_APP_PLUGIN_ARGUMENTS))
