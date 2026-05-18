// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_PLUGIN_REGISTRY_H
#define RAMIRIS_PLUGIN_REGISTRY_H

#include "ramiris/gear/core/rules/pfinder/plugin_finder.hpp"

#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace ramiris {

class plugin_registry {
public:
	plugin_registry() = default;
	explicit plugin_registry(std::vector<plugin_record> records);

	plugin_registry(plugin_registry&&) noexcept            = default;
	plugin_registry& operator=(plugin_registry&&) noexcept = default;

	plugin_registry(const plugin_registry&)            = delete;
	plugin_registry& operator=(const plugin_registry&) = delete;

	static plugin_registry load_from(const std::vector<std::filesystem::path>& roots);

	const std::vector<plugin_record>& records() const noexcept;

	const plugin_record* find(std::string_view name) const noexcept;
	const plugin_record* find_by_id(std::string_view id) const noexcept;
	std::vector<const plugin_record*> by_category(std::string_view category) const;
	std::vector<const plugin_record*> supporting_language(std::string_view language) const;

private:
	std::vector<plugin_record> records_;
};

inline plugin_registry::plugin_registry(std::vector<plugin_record> records)
	: records_(std::move(records))
{
	std::unordered_map<std::string, const plugin_record*> by_id;
	by_id.reserve(records_.size());

	for (const plugin_record& record : records_) {
		const std::string id = record.info.id();
		if (!by_id.emplace(id, &record).second) {
			throw std::runtime_error{"duplicate plugin id discovered: " + id};
		}
	}
}

inline plugin_registry plugin_registry::load_from(
	const std::vector<std::filesystem::path>& roots)
{
	return plugin_registry{plugin_finder{roots}.scan()};
}

inline const std::vector<plugin_record>& plugin_registry::records() const noexcept
{
	return records_;
}

inline const plugin_record* plugin_registry::find(std::string_view name) const noexcept
{
	const auto iterator = std::ranges::find_if(records_, [name](const plugin_record& record) {
		return record.info.name == name;
	});

	return iterator == records_.end() ? nullptr : &*iterator;
}

inline const plugin_record* plugin_registry::find_by_id(std::string_view id) const
	noexcept
{
	const auto iterator = std::ranges::find_if(records_, [id](const plugin_record& record) {
		return record.info.id() == id;
	});

	return iterator == records_.end() ? nullptr : &*iterator;
}

inline std::vector<const plugin_record*> plugin_registry::by_category(
	std::string_view category) const
{
	std::vector<const plugin_record*> matches;
	for (const plugin_record& record : records_) {
		if (record.info.category == category) {
			matches.push_back(&record);
		}
	}

	return matches;
}

inline std::vector<const plugin_record*> plugin_registry::supporting_language(
	std::string_view language) const
{
	std::vector<const plugin_record*> matches;
	for (const plugin_record& record : records_) {
		const auto language_it =
			std::ranges::find(record.info.languages, language);
		if (language_it != record.info.languages.end()) {
			matches.push_back(&record);
		}
	}

	return matches;
}

} // namespace ramiris

#endif // RAMIRIS_PLUGIN_REGISTRY_H
