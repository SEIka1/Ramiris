// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_REGISTRATION_H
#define RAMIRIS_REGISTRATION_H

#include "interfaces/plugin_base.hpp"

#include <string>
#include <vector>

namespace ramiris::detail {

template <typename PluginType>
class plugin_descriptor_cache {
public:
	plugin_descriptor_cache();

	const plugin_descriptor& descriptor() const noexcept;

private:
	PluginType plugin_;
	std::string name_;
	std::string version_;
	std::string category_;
	std::vector<std::string> language_storage_;
	std::vector<const char*> language_ptrs_;
	std::vector<std::string> dependency_storage_;
	std::vector<const char*> dependency_ptrs_;
	std::vector<command_arg_schema> argument_storage_;
	std::vector<plugin_argument_descriptor> argument_ptrs_;
	plugin_descriptor descriptor_{};
};

template <typename PluginType>
const plugin_descriptor& runtime_plugin_descriptor();

template <typename PluginType>
inline plugin_descriptor_cache<PluginType>::plugin_descriptor_cache()
{
	name_     = plugin_.name();
	version_  = plugin_.version();
	category_ = std::string{plugin_.category().to_string()};

	const auto languages = plugin_.languages();
	language_storage_.reserve(languages.size());
	language_ptrs_.reserve(languages.size());
	for (std::string_view language : languages) {
		language_storage_.emplace_back(language);
	}
	for (const std::string& language : language_storage_) {
		language_ptrs_.push_back(language.c_str());
	}

	const auto dependencies = plugin_.dependencies();
	dependency_storage_.reserve(dependencies.size());
	dependency_ptrs_.reserve(dependencies.size());
	for (const std::string& dependency : dependencies) {
		dependency_storage_.push_back(dependency);
	}
	for (const std::string& dependency : dependency_storage_) {
		dependency_ptrs_.push_back(dependency.c_str());
	}

	const auto arguments = plugin_.command_args();
	argument_storage_.reserve(arguments.size());
	argument_ptrs_.reserve(arguments.size());
	for (const command_arg_schema& argument : arguments) {
		argument_storage_.push_back(argument);
	}
	for (const command_arg_schema& argument : argument_storage_) {
		argument_ptrs_.push_back(plugin_argument_descriptor{
			argument.name.c_str(),
			argument.type.c_str(),
			argument.required,
			argument.default_value.empty() ? nullptr : argument.default_value.c_str(),
			argument.description.empty() ? nullptr : argument.description.c_str(),
		});
	}

	descriptor_ = plugin_descriptor{
		RAMIRIS_PLUGIN_DESCRIPTOR_ABI_VERSION,
		sizeof(plugin_descriptor),
		RAMIRIS_PLUGIN_DESCRIPTOR_ABI_CHECKSUM,
		RAMIRIS_API_MAJOR,
		RAMIRIS_API_MINOR,
		RAMIRIS_API_PATCH,
		name_.c_str(),
		version_.c_str(),
		category_.c_str(),
		language_ptrs_.empty() ? nullptr : language_ptrs_.data(),
		language_ptrs_.size(),
		dependency_ptrs_.empty() ? nullptr : dependency_ptrs_.data(),
		dependency_ptrs_.size(),
		argument_ptrs_.empty() ? nullptr : argument_ptrs_.data(),
		argument_ptrs_.size(),
		RAMIRIS_SDK_VERSION,
		RAMIRIS_COMPILER_ID,
		RAMIRIS_COMPILER_VERSION,
		RAMIRIS_PLUGIN_CXX_STANDARD,
		RAMIRIS_PLATFORM_ID,
	};
}

template <typename PluginType>
inline const plugin_descriptor& plugin_descriptor_cache<PluginType>::descriptor() const
	noexcept
{
	return descriptor_;
}

template <typename PluginType>
inline const plugin_descriptor& runtime_plugin_descriptor()
{
	static const plugin_descriptor_cache<PluginType> cache;
	return cache.descriptor();
}

} // namespace ramiris::detail

#define RAMIRIS_PLUGIN_API_VERSION(major, minor, patch) \
	::ramiris::ramiris_check_api_compatible((major), (minor), (patch))

	#define RAMIRIS_PLUGIN(PluginType)                                                   \
		extern "C" {                                                                     \
	bool ramiris_check_api_version(int major, int minor, int patch)                   \
	{                                                                                \
		return RAMIRIS_PLUGIN_API_VERSION(major, minor, patch);                      \
	}                                                                                \
	::ramiris::IPlugin* ramiris_create_plugin()                                      \
	{                                                                                \
		return new PluginType();                                                     \
	}                                                                                \
	void ramiris_destroy_plugin(::ramiris::IPlugin* p)                                \
	{                                                                                \
		delete p;                                                                    \
	}                                                                                \
	const ::ramiris::plugin_descriptor* ramiris_plugin_descriptor()                   \
	{                                                                                \
		return &::ramiris::detail::runtime_plugin_descriptor<PluginType>();           \
		}                                                                                \
		}

	#define RAMIRIS_PLUGIN_WITH_STATIC_METADATA(PluginType, PluginName, PluginVersion,   \
	                                            PluginCategory, PluginLanguages,         \
	                                            PluginLanguageCount, PluginDependencies, \
	                                            PluginDependencyCount, PluginArguments,  \
	                                            PluginArgumentCount)                     \
		namespace {                                                                      \
		inline constexpr ::ramiris::plugin_descriptor ramiris_static_plugin_descriptor{    \
			::ramiris::RAMIRIS_PLUGIN_DESCRIPTOR_ABI_VERSION,                            \
			sizeof(::ramiris::plugin_descriptor),                                        \
			::ramiris::RAMIRIS_PLUGIN_DESCRIPTOR_ABI_CHECKSUM,                           \
			::ramiris::RAMIRIS_API_MAJOR,                                                \
			::ramiris::RAMIRIS_API_MINOR,                                                \
			::ramiris::RAMIRIS_API_PATCH,                                                \
			PluginName,                                                                  \
			PluginVersion,                                                               \
			PluginCategory,                                                              \
			PluginLanguages,                                                             \
			PluginLanguageCount,                                                         \
			PluginDependencies,                                                          \
			PluginDependencyCount,                                                       \
			PluginArguments,                                                             \
			PluginArgumentCount,                                                         \
			::ramiris::RAMIRIS_SDK_VERSION,                                              \
			::ramiris::RAMIRIS_COMPILER_ID,                                              \
			::ramiris::RAMIRIS_COMPILER_VERSION,                                         \
			::ramiris::RAMIRIS_PLUGIN_CXX_STANDARD,                                      \
			::ramiris::RAMIRIS_PLATFORM_ID,                                              \
		};                                                                               \
		}                                                                                \
		extern "C" {                                                                     \
		bool ramiris_check_api_version(int major, int minor, int patch)                   \
		{                                                                                \
			return RAMIRIS_PLUGIN_API_VERSION(major, minor, patch);                      \
		}                                                                                \
		::ramiris::IPlugin* ramiris_create_plugin()                                      \
		{                                                                                \
			return new PluginType();                                                     \
		}                                                                                \
		void ramiris_destroy_plugin(::ramiris::IPlugin* p)                                \
		{                                                                                \
			delete p;                                                                    \
		}                                                                                \
		const ::ramiris::plugin_descriptor* ramiris_plugin_descriptor()                   \
		{                                                                                \
			return &ramiris_static_plugin_descriptor;                                    \
		}                                                                                \
		}

	#endif // RAMIRIS_REGISTRATION_H
