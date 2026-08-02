// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_TEMPLATE_ENGINE_H
#define RAMIRIS_TEMPLATE_ENGINE_H

#include "ramiris/gear/core/interface/value.hpp"

#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>

namespace ramiris {

class template_engine {
public:
	using variables = std::map<std::string, value>;

	static std::string render(std::string_view template_content,
	                          const variables& vars);

private:
	static std::string render_section(std::string_view content,
	                                  const variables& vars);
	static std::size_t find_block_close(std::string_view content,
	                                    std::size_t search_from,
	                                    std::string_view block_name);
	static const value* resolve(std::string_view expression,
	                            const variables& vars);
	static std::string value_to_string(const value& val);
	static bool value_to_bool(const value& val);
	static std::string_view trim(std::string_view text) noexcept;
	static bool starts_with_directive(std::string_view token,
	                                  std::string_view directive) noexcept;
};

inline std::string template_engine::render(std::string_view template_content,
                                           const variables& vars)
{
	return render_section(template_content, vars);
}

inline std::string template_engine::render_section(std::string_view content,
                                                   const variables& vars)
{
	std::string output;
	std::size_t cursor = 0;

	while (cursor < content.size()) {
		const std::size_t open = content.find("{{", cursor);
		if (open == std::string_view::npos) {
			output.append(content.substr(cursor));
			break;
		}

		output.append(content.substr(cursor, open - cursor));
		const std::size_t close = content.find("}}", open + 2);
		if (close == std::string_view::npos) {
			throw std::runtime_error{"template tag is not closed"};
		}

		const std::string_view token = trim(content.substr(open + 2, close - open - 2));
		if (starts_with_directive(token, "#if")) {
			const std::string_view condition = trim(token.substr(3));
			const std::size_t body_begin     = close + 2;
			const std::size_t block_close    = find_block_close(content, body_begin, "if");
			const std::size_t close_end      = content.find("}}", block_close + 2);
			const std::string_view body =
				content.substr(body_begin, block_close - body_begin);

			const value* condition_value = resolve(condition, vars);
			if (condition_value != nullptr && value_to_bool(*condition_value)) {
				output += render_section(body, vars);
			}
			cursor = close_end + 2;
			continue;
		}

		if (starts_with_directive(token, "#each")) {
			const std::string_view list_name = trim(token.substr(5));
			const std::size_t body_begin     = close + 2;
			const std::size_t block_close    = find_block_close(content, body_begin, "each");
			const std::size_t close_end      = content.find("}}", block_close + 2);
			const std::string_view body =
				content.substr(body_begin, block_close - body_begin);

			const value* list_value = resolve(list_name, vars);
			if (list_value != nullptr && list_value->is_list()) {
				for (const value& item : list_value->as_list()) {
					variables nested = vars;
					nested["this"]   = item;
					output += render_section(body, nested);
				}
			}
			cursor = close_end + 2;
			continue;
		}

		if (starts_with_directive(token, "/if") || starts_with_directive(token, "/each")) {
			throw std::runtime_error{"unexpected template block close"};
		}

		const value* variable = resolve(token, vars);
		if (variable != nullptr) {
			output += value_to_string(*variable);
		}
		cursor = close + 2;
	}

	return output;
}

inline std::size_t template_engine::find_block_close(std::string_view content,
                                                     std::size_t search_from,
                                                     std::string_view block_name)
{
	std::size_t cursor = search_from;
	int depth          = 1;
	const std::string open_directive = "#" + std::string{block_name};
	const std::string close_directive = "/" + std::string{block_name};

	while (cursor < content.size()) {
		const std::size_t open = content.find("{{", cursor);
		if (open == std::string_view::npos) {
			break;
		}
		const std::size_t close = content.find("}}", open + 2);
		if (close == std::string_view::npos) {
			throw std::runtime_error{"template tag is not closed"};
		}

		const std::string_view token =
			trim(content.substr(open + 2, close - open - 2));
		if (starts_with_directive(token, open_directive)) {
			++depth;
		} else if (starts_with_directive(token, close_directive)) {
			--depth;
			if (depth == 0) {
				return open;
			}
		}

		cursor = close + 2;
	}

	throw std::runtime_error{"template block '{{#" + std::string{block_name} +
	                         "}}' is not closed"};
}

inline const value* template_engine::resolve(std::string_view expression,
                                             const variables& vars)
{
	expression = trim(expression);
	if (expression.empty()) {
		return nullptr;
	}

	const value* current = nullptr;
	std::size_t cursor   = 0;
	while (cursor <= expression.size()) {
		const std::size_t dot = expression.find('.', cursor);
		const std::string_view segment =
			dot == std::string_view::npos
				? expression.substr(cursor)
				: expression.substr(cursor, dot - cursor);
		if (segment.empty()) {
			return nullptr;
		}

		if (current == nullptr) {
			const auto root = vars.find(std::string{segment});
			if (root == vars.end()) {
				return nullptr;
			}
			current = &root->second;
		} else {
			if (!current->is_map()) {
				return nullptr;
			}
			const auto& map = current->as_map();
			const auto it   = map.find(std::string{segment});
			if (it == map.end()) {
				return nullptr;
			}
			current = &it->second;
		}

		if (dot == std::string_view::npos) {
			break;
		}
		cursor = dot + 1;
	}

	return current;
}

inline std::string template_engine::value_to_string(const value& val)
{
	if (val.is_string()) {
		return val.as_string();
	}
	if (val.is_integer()) {
		return std::to_string(val.as_integer());
	}
	if (val.is_boolean()) {
		return val.as_boolean() ? "true" : "false";
	}
	return {};
}

inline bool template_engine::value_to_bool(const value& val)
{
	if (val.is_boolean()) {
		return val.as_boolean();
	}
	if (val.is_integer()) {
		return val.as_integer() != 0;
	}
	if (val.is_string()) {
		return !val.as_string().empty();
	}
	if (val.is_list()) {
		return !val.as_list().empty();
	}
	if (val.is_map()) {
		return !val.as_map().empty();
	}
	return false;
}

inline std::string_view template_engine::trim(std::string_view text) noexcept
{
	while (!text.empty() && (text.front() == ' ' || text.front() == '\t' ||
	                        text.front() == '\n' || text.front() == '\r')) {
		text.remove_prefix(1);
	}
	while (!text.empty() && (text.back() == ' ' || text.back() == '\t' ||
	                        text.back() == '\n' || text.back() == '\r')) {
		text.remove_suffix(1);
	}
	return text;
}

inline bool template_engine::starts_with_directive(std::string_view token,
                                                   std::string_view directive) noexcept
{
	if (!token.starts_with(directive)) {
		return false;
	}
	return token.size() == directive.size() ||
	       token[directive.size()] == ' ' ||
	       token[directive.size()] == '\t';
}

} // namespace ramiris

#endif // RAMIRIS_TEMPLATE_ENGINE_H
