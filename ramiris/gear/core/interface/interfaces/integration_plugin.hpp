// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_INTEGRATION_PLUGIN_H
#define RAMIRIS_INTEGRATION_PLUGIN_H

#include "plugin_base.hpp"

namespace ramiris {

class IIntegrationPlugin : public IPlugin {
public:
	p_category category() const final;
	void generate(project_context& ctx) override;
	virtual std::string_view integration_name() const = 0;
	virtual void setup_integration(project_context& ctx) = 0;
	virtual std::vector<std::string> get_config_files() const = 0;
};

inline p_category IIntegrationPlugin::category() const
{
	return p_category{p_category::integration()};
}

inline void IIntegrationPlugin::generate(project_context& ctx)
{
	setup_integration(ctx);
}

} // namespace ramiris

#endif // RAMIRIS_INTEGRATION_PLUGIN_H
