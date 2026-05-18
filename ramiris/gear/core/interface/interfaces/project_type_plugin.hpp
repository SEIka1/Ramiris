// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_PROJECT_TYPE_PLUGIN_H
#define RAMIRIS_PROJECT_TYPE_PLUGIN_H

#include "plugin_base.hpp"

namespace ramiris {

class IProjectTypePlugin : public IPlugin {
public:
	p_category category() const final;
	void generate(project_context& ctx) override;
	virtual void generate_source(project_context& ctx) = 0;
	virtual void generate_tests(project_context& ctx);
	virtual void generate_assets(project_context& ctx);
};

inline p_category IProjectTypePlugin::category() const
{
	return p_category{p_category::project_type()};
}

inline void IProjectTypePlugin::generate(project_context& ctx)
{
	generate_source(ctx);
}

inline void IProjectTypePlugin::generate_tests(project_context&)
{
}

inline void IProjectTypePlugin::generate_assets(project_context&)
{
}

} // namespace ramiris

#endif // RAMIRIS_PROJECT_TYPE_PLUGIN_H
