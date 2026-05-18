// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_DEPENDENCY_CONTROLLER_H
#define RAMIRIS_DEPENDENCY_CONTROLLER_H

#include "../pfinder/plugin_finder.hpp"

#include <algorithm>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace ramiris {

class dependency_controller {
public:
	static std::vector<const plugin_record*> sort(
		const std::vector<plugin_record>& plugins);

private:
	enum class visit_state {
		unvisited,
		visiting,
		visited
	};

	static std::string join_cycle(const std::vector<std::string>& stack,
	                              std::string_view repeated);
};

inline std::vector<const plugin_record*> dependency_controller::sort(
	const std::vector<plugin_record>& plugins)
{
	std::unordered_map<std::string, const plugin_record*> by_id;
	std::unordered_map<std::string, visit_state> states;
	by_id.reserve(plugins.size());
	states.reserve(plugins.size());

	for (const plugin_record& plugin : plugins) {
		if (plugin.info.name.empty() || plugin.info.category.empty()) {
			throw std::runtime_error{
				"plugin without category/name cannot be dependency-sorted"};
		}

		const std::string id = plugin.info.id();
		if (!is_qualified_plugin_id(id)) {
			throw std::runtime_error{"plugin has invalid id '" + id + "'"};
		}
		if (!by_id.emplace(id, &plugin).second) {
			throw std::runtime_error{"duplicate plugin id '" + id + "'"};
		}
		states.emplace(id, visit_state::unvisited);
	}

	std::vector<const plugin_record*> sorted;
	std::vector<std::string> stack;

	const std::function<void(const plugin_record&)> visit =
		[&](const plugin_record& plugin) {
			const std::string plugin_id = plugin.info.id();
			visit_state& state = states.at(plugin_id);
			if (state == visit_state::visited) {
				return;
			}
			if (state == visit_state::visiting) {
				throw std::runtime_error{"plugin dependency cycle: " +
				                         join_cycle(stack, plugin_id)};
			}

			state = visit_state::visiting;
			stack.push_back(plugin_id);

			for (const std::string& dependency_name : plugin.info.dependencies) {
				if (!is_qualified_plugin_id(dependency_name)) {
					throw std::runtime_error{"plugin '" + plugin_id +
					                         "' declares invalid dependency '" +
					                         dependency_name +
					                         "'. Use category/name"};
				}

				const auto dependency_it = by_id.find(dependency_name);
				if (dependency_it == by_id.end()) {
					throw std::runtime_error{"plugin '" + plugin_id +
					                         "' depends on missing plugin '" +
					                         dependency_name + "'"};
				}
				visit(*dependency_it->second);
			}

			stack.pop_back();
			state = visit_state::visited;
			sorted.push_back(&plugin);
		};

	for (const plugin_record& plugin : plugins) {
		visit(plugin);
	}

	return sorted;
}

inline std::string dependency_controller::join_cycle(
	const std::vector<std::string>& stack, std::string_view repeated)
{
	std::string cycle;
	const auto cycle_begin = std::ranges::find(stack, repeated);
	for (auto it = cycle_begin; it != stack.end(); ++it) {
		if (!cycle.empty()) {
			cycle += " -> ";
		}
		cycle += *it;
	}

	if (!cycle.empty()) {
		cycle += " -> ";
	}
	cycle += repeated;
	return cycle;
}

} // namespace ramiris

#endif // RAMIRIS_DEPENDENCY_CONTROLLER_H
