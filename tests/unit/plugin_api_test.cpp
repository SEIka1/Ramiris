#include <gtest/gtest.h>

#include "ramiris/gear/core/interface/interfaces/generator_plugin.hpp"
#include "ramiris/gear/core/interface/registration.hpp"

#include <iterator>

namespace {

class RuntimeDescriptorPlugin final : public ramiris::IGeneratorPlugin {
public:
	std::string name() const override
	{
		return "runtime-descriptor";
	}

	std::string version() const override
	{
		return "1.2.3";
	}

	std::vector<std::string_view> languages() const override
	{
		return {"cpp", "python"};
	}

	std::vector<std::string> dependencies() const override
	{
		return {"build-system/cmake"};
	}

	std::vector<ramiris::command_arg_schema> command_args() const override
	{
		return {
			ramiris::command_arg_schema{
				"output",
				"string",
				true,
				{},
				"Output file path",
			},
		};
	}

	void generate(ramiris::project_context&) override
	{
	}

	std::string_view generator_name() const override
	{
		return "runtime-descriptor";
	}
};

class MetadataPlugin final : public ramiris::IGeneratorPlugin {
public:
	MetadataPlugin()
	{
		++constructions;
	}

	std::string name() const override
	{
		return "metadata";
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
		return "metadata";
	}

	inline static int constructions = 0;
};

inline constexpr const char* METADATA_PLUGIN_LANGUAGES[] = {"cpp", "python"};

} // namespace

RAMIRIS_PLUGIN_WITH_STATIC_METADATA(
	MetadataPlugin,
	"metadata",
	"0.1.0",
	"generator",
	METADATA_PLUGIN_LANGUAGES,
	std::size(METADATA_PLUGIN_LANGUAGES),
	nullptr,
	0,
	nullptr,
	0)

TEST(PluginApi, CategoriesAreStable)
{
	EXPECT_EQ(ramiris::p_category{ramiris::p_category::language()}.to_string(), "language");
	EXPECT_EQ(ramiris::p_category{ramiris::p_category::build_system()}.to_string(),
	          "build-system");
	EXPECT_EQ(ramiris::p_category{ramiris::p_category::generator()}.to_string(),
	          "generator");
	EXPECT_EQ(ramiris::p_category{ramiris::p_category::custom()}.to_string(), "custom");
}

TEST(PluginApi, RuntimeDescriptorCacheReadsPluginMetadata)
{
	const auto& descriptor =
		ramiris::detail::runtime_plugin_descriptor<RuntimeDescriptorPlugin>();

	EXPECT_TRUE(ramiris::plugin_descriptor_abi_compatible(&descriptor));
	EXPECT_EQ(descriptor.descriptor_abi_version,
	          ramiris::RAMIRIS_PLUGIN_DESCRIPTOR_ABI_VERSION);
	EXPECT_EQ(descriptor.descriptor_size, sizeof(ramiris::plugin_descriptor));
	EXPECT_EQ(descriptor.descriptor_abi_checksum,
	          ramiris::RAMIRIS_PLUGIN_DESCRIPTOR_ABI_CHECKSUM);
	EXPECT_EQ(descriptor.api_major, ramiris::RAMIRIS_API_MAJOR);
	EXPECT_EQ(descriptor.api_minor, ramiris::RAMIRIS_API_MINOR);
	EXPECT_EQ(descriptor.api_patch, ramiris::RAMIRIS_API_PATCH);
	EXPECT_EQ(std::string_view{descriptor.name}, "runtime-descriptor");
	EXPECT_EQ(std::string_view{descriptor.version}, "1.2.3");
	EXPECT_EQ(std::string_view{descriptor.category}, "generator");
	ASSERT_EQ(descriptor.language_count, 2);
	EXPECT_EQ(std::string_view{descriptor.languages[0]}, "cpp");
	EXPECT_EQ(std::string_view{descriptor.languages[1]}, "python");
	ASSERT_EQ(descriptor.dependency_count, 1);
	EXPECT_EQ(std::string_view{descriptor.dependencies[0]}, "build-system/cmake");
	ASSERT_EQ(descriptor.argument_count, 1);
	EXPECT_EQ(std::string_view{descriptor.arguments[0].name}, "output");
	EXPECT_EQ(std::string_view{descriptor.arguments[0].type}, "string");
	EXPECT_TRUE(descriptor.arguments[0].required);
	EXPECT_EQ(std::string_view{descriptor.arguments[0].description}, "Output file path");
	EXPECT_EQ(std::string_view{descriptor.sdk_version}, ramiris::RAMIRIS_SDK_VERSION);
	EXPECT_EQ(std::string_view{descriptor.compiler_id}, ramiris::RAMIRIS_COMPILER_ID);
	EXPECT_EQ(std::string_view{descriptor.platform_id}, ramiris::RAMIRIS_PLATFORM_ID);
	EXPECT_EQ(descriptor.cxx_standard, ramiris::RAMIRIS_PLUGIN_CXX_STANDARD);
	EXPECT_TRUE(ramiris::plugin_descriptor_toolchain_compatible(&descriptor));
}

TEST(PluginApi, MetadataMacroExportsDescriptorWithoutRuntimeDiscovery)
{
	MetadataPlugin::constructions = 0;
	const auto* descriptor = ramiris_plugin_descriptor();

	ASSERT_NE(descriptor, nullptr);
	EXPECT_TRUE(ramiris::plugin_descriptor_abi_compatible(descriptor));
	EXPECT_EQ(std::string_view{descriptor->name}, "metadata");
	EXPECT_EQ(std::string_view{descriptor->version}, "0.1.0");
	EXPECT_EQ(std::string_view{descriptor->category}, "generator");
	ASSERT_EQ(descriptor->language_count, 2);
	EXPECT_EQ(std::string_view{descriptor->languages[0]}, "cpp");
	EXPECT_EQ(std::string_view{descriptor->languages[1]}, "python");
	EXPECT_EQ(descriptor->dependency_count, 0);
	EXPECT_EQ(descriptor->argument_count, 0);
	EXPECT_TRUE(ramiris::plugin_descriptor_toolchain_compatible(descriptor));
	EXPECT_TRUE(ramiris_check_api_version(ramiris::RAMIRIS_API_MAJOR,
	                                      ramiris::RAMIRIS_API_MINOR,
	                                      ramiris::RAMIRIS_API_PATCH));
	EXPECT_EQ(MetadataPlugin::constructions, 0);
}

TEST(PluginApi, ValueAccessorsFailExplicitlyOnTypeMismatch)
{
	ramiris::value number{42};
	ramiris::value truth{true};
	ramiris::value text{"ramiris"};

	EXPECT_TRUE(number.is_integer());
	EXPECT_TRUE(truth.is_boolean());
	EXPECT_TRUE(text.is_string());
	EXPECT_EQ(number.try_string(), nullptr);
	ASSERT_NE(number.try_integer(), nullptr);
	EXPECT_EQ(*number.try_integer(), 42);
	EXPECT_THROW((void)number.as_string(), std::logic_error);
}
