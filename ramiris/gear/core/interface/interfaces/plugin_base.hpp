// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_PLUGIN_BASE_H
#define RAMIRIS_PLUGIN_BASE_H

#include "../metadata.hpp"
#include "../project_context.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace ramiris {

class IPlugin {
public:
	IPlugin() = default;
	virtual ~IPlugin() = default;

	virtual std::string name() const = 0;
	virtual std::string version() const = 0;
	virtual std::vector<std::string_view> languages() const = 0;
	virtual p_category category() const = 0;
	virtual void generate(project_context& ctx) = 0;
	virtual std::vector<std::string> dependencies() const;
	virtual std::vector<command_arg_schema> command_args() const;
	virtual bool init();
	virtual bool checkEnvironment() const;
	virtual void shutdown();
};

inline std::vector<std::string> IPlugin::dependencies() const
{
	return {};
}

inline std::vector<command_arg_schema> IPlugin::command_args() const
{
	return {};
}

inline bool IPlugin::init()
{
	return true;
}

inline bool IPlugin::checkEnvironment() const
{
	return true;
}

inline void IPlugin::shutdown()
{
}

} // namespace ramiris

#endif // RAMIRIS_PLUGIN_BASE_H
