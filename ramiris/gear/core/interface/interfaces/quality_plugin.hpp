// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_QUALITY_PLUGIN_H
#define RAMIRIS_QUALITY_PLUGIN_H

#include "plugin_base.hpp"

namespace ramiris {

class IQualityPlugin : public IPlugin {
public:
	p_category category() const final;
	void generate(project_context& ctx) override;
	virtual void setup(project_context& ctx) = 0;
	virtual std::string check_command() const = 0;
	virtual std::string format_command() const;
	virtual std::string analyze_command() const;
};

inline p_category IQualityPlugin::category() const
{
	return p_category{p_category::quality()};
}

inline void IQualityPlugin::generate(project_context& ctx)
{
	setup(ctx);
}

inline std::string IQualityPlugin::format_command() const
{
	return {};
}

inline std::string IQualityPlugin::analyze_command() const
{
	return {};
}

} // namespace ramiris

#endif // RAMIRIS_QUALITY_PLUGIN_H
