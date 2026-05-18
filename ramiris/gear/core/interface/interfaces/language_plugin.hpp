// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_LANGUAGE_PLUGIN_H
#define RAMIRIS_LANGUAGE_PLUGIN_H

#include "plugin_base.hpp"

namespace ramiris {

class ILanguagePlugin : public IPlugin {
public:
	p_category category() const final;
	void generate(project_context& ctx) override;
	virtual std::string_view language_name() const = 0;
	virtual void create_project(project_context& ctx) = 0;
};

inline p_category ILanguagePlugin::category() const
{
	return p_category{p_category::language()};
}

inline void ILanguagePlugin::generate(project_context& ctx)
{
	create_project(ctx);
}

} // namespace ramiris

#endif // RAMIRIS_LANGUAGE_PLUGIN_H
