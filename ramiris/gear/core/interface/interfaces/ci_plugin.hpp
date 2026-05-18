// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_CI_PLUGIN_H
#define RAMIRIS_CI_PLUGIN_H

#include "plugin_base.hpp"

namespace ramiris {

class ICIPlugin : public IPlugin {
public:
	p_category category() const final;
	void generate(project_context& ctx) override;
	virtual void generate_workflow(project_context& ctx) = 0;
	virtual std::string_view provider_name() const = 0;
};

inline p_category ICIPlugin::category() const
{
	return p_category{p_category::ci()};
}

inline void ICIPlugin::generate(project_context& ctx)
{
	generate_workflow(ctx);
}

} // namespace ramiris

#endif // RAMIRIS_CI_PLUGIN_H
