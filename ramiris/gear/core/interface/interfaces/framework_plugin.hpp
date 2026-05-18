// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_FRAMEWORK_PLUGIN_H
#define RAMIRIS_FRAMEWORK_PLUGIN_H

#include "plugin_base.hpp"

namespace ramiris {

class IFrameworkPlugin : public IPlugin {
public:
	p_category category() const final;
	void generate(project_context& ctx) override;
	virtual std::string_view framework_name() const = 0;
	virtual void setup_framework(project_context& ctx) = 0;
	virtual std::vector<std::string> get_dependencies() const;
};

inline p_category IFrameworkPlugin::category() const
{
	return p_category{p_category::framework()};
}

inline void IFrameworkPlugin::generate(project_context& ctx)
{
	setup_framework(ctx);
}

inline std::vector<std::string> IFrameworkPlugin::get_dependencies() const
{
	return {};
}

} // namespace ramiris

#endif // RAMIRIS_FRAMEWORK_PLUGIN_H
