// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_GENERATOR_PLUGIN_H
#define RAMIRIS_GENERATOR_PLUGIN_H

#include "plugin_base.hpp"

namespace ramiris {

class IGeneratorPlugin : public IPlugin {
public:
	p_category category() const final;
	void generate(project_context& ctx) override = 0;
	virtual std::string_view generator_name() const = 0;
};

inline p_category IGeneratorPlugin::category() const
{
	return p_category{p_category::generator()};
}

} // namespace ramiris

#endif // RAMIRIS_GENERATOR_PLUGIN_H
