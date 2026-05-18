// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_METADATA_H
#define RAMIRIS_METADATA_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace ramiris {

inline constexpr int RAMIRIS_API_MAJOR = 0;
inline constexpr int RAMIRIS_API_MINOR = 1;
inline constexpr int RAMIRIS_API_PATCH = 1;

inline constexpr int PLUGIN_API_MAJOR = RAMIRIS_API_MAJOR;
inline constexpr int PLUGIN_API_MINOR = RAMIRIS_API_MINOR;
inline constexpr int PLUGIN_API_PATCH = RAMIRIS_API_PATCH;

inline constexpr const char* RAMIRIS_SDK_VERSION = "0.1.0";
inline constexpr int RAMIRIS_PLUGIN_CXX_STANDARD = 26;

#if defined(_WIN32)
inline constexpr const char* RAMIRIS_PLATFORM_ID = "windows";
#elif defined(__APPLE__)
inline constexpr const char* RAMIRIS_PLATFORM_ID = "macos";
#elif defined(__linux__)
inline constexpr const char* RAMIRIS_PLATFORM_ID = "linux";
#else
inline constexpr const char* RAMIRIS_PLATFORM_ID = "unknown";
#endif

#if defined(__clang__)
inline constexpr const char* RAMIRIS_COMPILER_ID = "clang";
inline constexpr const char* RAMIRIS_COMPILER_VERSION = __clang_version__;
#elif defined(__GNUC__)
inline constexpr const char* RAMIRIS_COMPILER_ID = "gcc";
inline constexpr const char* RAMIRIS_COMPILER_VERSION = __VERSION__;
#elif defined(_MSC_VER)
#	define RAMIRIS_STRINGIFY_DETAIL(value) #value
#	define RAMIRIS_STRINGIFY(value) RAMIRIS_STRINGIFY_DETAIL(value)
inline constexpr const char* RAMIRIS_COMPILER_ID = "msvc";
inline constexpr const char* RAMIRIS_COMPILER_VERSION = RAMIRIS_STRINGIFY(_MSC_VER);
#else
inline constexpr const char* RAMIRIS_COMPILER_ID = "unknown";
inline constexpr const char* RAMIRIS_COMPILER_VERSION = "unknown";
#endif

inline constexpr std::uint32_t RAMIRIS_PLUGIN_DESCRIPTOR_ABI_VERSION = 2;
inline constexpr std::uint64_t RAMIRIS_PLUGIN_DESCRIPTOR_ABI_CHECKSUM =
	0x52414d4952495345ull;

struct p_category {
	enum class category {
		LANGUAGE,
		BUILD_SYSTEM,
		PACKAGE_MANAGER,
		PROJECT_TYPE,
		QUALITY,
		CI,
		GENERATOR,
		FRAMEWORK,
		INTEGRATION,
		CUSTOM
	};

	category value;

	constexpr p_category() noexcept;
	constexpr explicit p_category(category cat) noexcept;

	bool operator==(const p_category& other) const noexcept;
	bool operator!=(const p_category& other) const noexcept;

	std::string_view to_string() const noexcept;

	static constexpr category language() noexcept;
	static constexpr category build_system() noexcept;
	static constexpr category package_manager() noexcept;
	static constexpr category project_type() noexcept;
	static constexpr category quality() noexcept;
	static constexpr category ci() noexcept;
	static constexpr category generator() noexcept;
	static constexpr category framework() noexcept;
	static constexpr category integration() noexcept;
	static constexpr category custom() noexcept;
};

struct command_arg_schema {
	std::string name;
	std::string type;
	bool required = false;
	std::string default_value;
	std::string description;
};

struct plugin_argument_descriptor {
	const char* name;
	const char* type;
	bool required;
	const char* default_value;
	const char* description;
};

struct plugin_descriptor {
	std::uint32_t descriptor_abi_version;
	std::uint32_t descriptor_size;
	std::uint64_t descriptor_abi_checksum;
	int api_major;
	int api_minor;
	int api_patch;
	const char* name;
	const char* version;
	const char* category;
	const char* const* languages;
	std::size_t language_count;
	const char* const* dependencies;
	std::size_t dependency_count;
	const plugin_argument_descriptor* arguments;
	std::size_t argument_count;
	const char* sdk_version;
	const char* compiler_id;
	const char* compiler_version;
	int cxx_standard;
	const char* platform_id;
};

inline std::string make_plugin_id(std::string_view category,
                                  std::string_view name);
inline bool is_safe_plugin_id_segment(std::string_view segment) noexcept;
inline bool is_qualified_plugin_id(std::string_view id) noexcept;
inline bool is_supported_command_arg_type(std::string_view type) noexcept;

constexpr p_category::p_category() noexcept : value(category::CUSTOM)
{
}

constexpr p_category::p_category(category cat) noexcept : value(cat)
{
}

inline bool p_category::operator==(const p_category& other) const noexcept
{
	return value == other.value;
}

inline bool p_category::operator!=(const p_category& other) const noexcept
{
	return value != other.value;
}

inline std::string_view p_category::to_string() const noexcept
{
	switch (value) {
	case category::LANGUAGE: return "language";
	case category::BUILD_SYSTEM: return "build-system";
	case category::PACKAGE_MANAGER: return "package-manager";
	case category::PROJECT_TYPE: return "project-type";
	case category::QUALITY: return "quality";
	case category::CI: return "ci";
	case category::GENERATOR: return "generator";
	case category::FRAMEWORK: return "framework";
	case category::INTEGRATION: return "integration";
	case category::CUSTOM: return "custom";
	}

	return "unknown";
}

constexpr p_category::category p_category::language() noexcept
{
	return category::LANGUAGE;
}

constexpr p_category::category p_category::build_system() noexcept
{
	return category::BUILD_SYSTEM;
}

constexpr p_category::category p_category::package_manager() noexcept
{
	return category::PACKAGE_MANAGER;
}

constexpr p_category::category p_category::project_type() noexcept
{
	return category::PROJECT_TYPE;
}

constexpr p_category::category p_category::quality() noexcept
{
	return category::QUALITY;
}

constexpr p_category::category p_category::ci() noexcept
{
	return category::CI;
}

constexpr p_category::category p_category::generator() noexcept
{
	return category::GENERATOR;
}

constexpr p_category::category p_category::framework() noexcept
{
	return category::FRAMEWORK;
}

constexpr p_category::category p_category::integration() noexcept
{
	return category::INTEGRATION;
}

constexpr p_category::category p_category::custom() noexcept
{
	return category::CUSTOM;
}

inline bool ramiris_check_api_compatible(int major, int minor, int) noexcept
{
	return major == RAMIRIS_API_MAJOR && minor >= RAMIRIS_API_MINOR;
}

inline bool plugin_descriptor_abi_compatible(const plugin_descriptor* descriptor) noexcept
{
	return descriptor != nullptr &&
	       descriptor->descriptor_abi_version == RAMIRIS_PLUGIN_DESCRIPTOR_ABI_VERSION &&
	       descriptor->descriptor_size >= sizeof(plugin_descriptor) &&
	       descriptor->descriptor_abi_checksum == RAMIRIS_PLUGIN_DESCRIPTOR_ABI_CHECKSUM;
}

inline bool ramiris_cstr_equal(const char* left, std::string_view right) noexcept
{
	return left != nullptr && std::string_view{left} == right;
}

inline std::string make_plugin_id(std::string_view category,
                                  std::string_view name)
{
	std::string id{category};
	id += '/';
	id += name;
	return id;
}

inline bool is_safe_plugin_id_segment(std::string_view segment) noexcept
{
	if (segment.empty() || segment == "." || segment == "..") {
		return false;
	}

	for (const char ch : segment) {
		const bool is_lower = ch >= 'a' && ch <= 'z';
		const bool is_upper = ch >= 'A' && ch <= 'Z';
		const bool is_digit = ch >= '0' && ch <= '9';
		if (!is_lower && !is_upper && !is_digit && ch != '-' && ch != '_' &&
		    ch != '.') {
			return false;
		}
	}

	return true;
}

inline bool is_qualified_plugin_id(std::string_view id) noexcept
{
	const std::size_t separator = id.find('/');
	if (separator == std::string_view::npos || separator == 0 ||
	    separator + 1 >= id.size() ||
	    id.find('/', separator + 1) != std::string_view::npos) {
		return false;
	}

	return is_safe_plugin_id_segment(id.substr(0, separator)) &&
	       is_safe_plugin_id_segment(id.substr(separator + 1));
}

inline bool is_supported_command_arg_type(std::string_view type) noexcept
{
	return type == "string" || type == "integer" || type == "boolean" ||
	       type == "list" || type == "map";
}

inline bool plugin_descriptor_toolchain_compatible(const plugin_descriptor* descriptor)
	noexcept
{
	return plugin_descriptor_abi_compatible(descriptor) &&
	       ramiris_cstr_equal(descriptor->sdk_version, RAMIRIS_SDK_VERSION) &&
	       ramiris_cstr_equal(descriptor->compiler_id, RAMIRIS_COMPILER_ID) &&
	       ramiris_cstr_equal(descriptor->compiler_version, RAMIRIS_COMPILER_VERSION) &&
	       ramiris_cstr_equal(descriptor->platform_id, RAMIRIS_PLATFORM_ID) &&
	       descriptor->cxx_standard <= RAMIRIS_PLUGIN_CXX_STANDARD;
}

} // namespace ramiris

#endif // RAMIRIS_METADATA_H
