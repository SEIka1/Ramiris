// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_PACKAGE_MANAGER_PLUGIN_H
#define RAMIRIS_PACKAGE_MANAGER_PLUGIN_H

#include "plugin_base.hpp"

namespace ramiris {

class IPackageManagerPlugin : public IPlugin {
public:
	p_category category() const final;
	void generate(project_context& ctx) override;
	virtual void add_dependency(std::string_view name, std::string_view version) = 0;
	virtual void generate_manifest(project_context& ctx) = 0;
	virtual std::string install_command() const = 0;
};

inline p_category IPackageManagerPlugin::category() const
{
	return p_category{p_category::package_manager()};
}

inline void IPackageManagerPlugin::generate(project_context& ctx)
{
	generate_manifest(ctx);
}

} // namespace ramiris

#endif // RAMIRIS_PACKAGE_MANAGER_PLUGIN_H
