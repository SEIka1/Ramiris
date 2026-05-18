// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_BUILD_SYSTEM_PLUGIN_H
#define RAMIRIS_BUILD_SYSTEM_PLUGIN_H

#include "plugin_base.hpp"

namespace ramiris {

class IBuildSystemPlugin : public IPlugin {
public:
	p_category category() const final;
	void generate(project_context& ctx) override = 0;
	virtual std::string_view build_command() const = 0;
	virtual std::string run_command() const;
	virtual std::string clean_command() const;
	virtual std::string test_command() const;
};

inline p_category IBuildSystemPlugin::category() const
{
	return p_category{p_category::build_system()};
}

inline std::string IBuildSystemPlugin::run_command() const
{
	return {};
}

inline std::string IBuildSystemPlugin::clean_command() const
{
	return {};
}

inline std::string IBuildSystemPlugin::test_command() const
{
	return {};
}

} // namespace ramiris

#endif // RAMIRIS_BUILD_SYSTEM_PLUGIN_H
