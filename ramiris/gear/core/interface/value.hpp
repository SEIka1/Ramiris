// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_VALUE_H
#define RAMIRIS_VALUE_H

#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace ramiris {

struct value {
	enum class type {
		empty,
		string,
		integer,
		boolean,
		list,
		map
	};

	type t = type::empty;
	std::string string_val;
	int64_t integer_val = 0;
	bool boolean_val = false;
	std::vector<value> list_val;
	std::map<std::string, value> map_val;

	value() = default;
	explicit value(std::string_view v);
	explicit value(const char* v);
	explicit value(int64_t v);
	template <typename Integer,
	          typename = std::enable_if_t<std::is_integral_v<Integer> &&
	                                      !std::is_same_v<std::remove_cv_t<Integer>, bool> &&
	                                      !std::is_same_v<std::remove_cv_t<Integer>, int64_t>>>
	explicit value(Integer v);
	explicit value(bool v);
	explicit value(const std::vector<value>& v);
	explicit value(const std::map<std::string, value>& v);

	bool is_string() const noexcept;
	bool is_integer() const noexcept;
	bool is_boolean() const noexcept;
	bool is_list() const noexcept;
	bool is_map() const noexcept;
	bool is_empty() const noexcept;

	const std::string* try_string() const noexcept;
	const int64_t* try_integer() const noexcept;
	const bool* try_boolean() const noexcept;
	const std::vector<value>* try_list() const noexcept;
	const std::map<std::string, value>* try_map() const noexcept;

	const std::string& as_string() const;
	int64_t as_integer() const;
	bool as_boolean() const;
	const std::vector<value>& as_list() const;
	const std::map<std::string, value>& as_map() const;

private:
	void require_type(type expected, std::string_view accessor) const;
};

inline value::value(std::string_view v) : t(type::string), string_val(v)
{
}

inline value::value(const char* v) : value(std::string_view{v})
{
}

inline value::value(int64_t v) : t(type::integer), integer_val(v)
{
}

template <typename Integer, typename>
inline value::value(Integer v) : value(static_cast<int64_t>(v))
{
}

inline value::value(bool v) : t(type::boolean), boolean_val(v)
{
}

inline value::value(const std::vector<value>& v) : t(type::list), list_val(v)
{
}

inline value::value(const std::map<std::string, value>& v) : t(type::map), map_val(v)
{
}

inline bool value::is_string() const noexcept
{
	return t == type::string;
}

inline bool value::is_integer() const noexcept
{
	return t == type::integer;
}

inline bool value::is_boolean() const noexcept
{
	return t == type::boolean;
}

inline bool value::is_list() const noexcept
{
	return t == type::list;
}

inline bool value::is_map() const noexcept
{
	return t == type::map;
}

inline bool value::is_empty() const noexcept
{
	return t == type::empty;
}

inline const std::string* value::try_string() const noexcept
{
	return is_string() ? &string_val : nullptr;
}

inline const int64_t* value::try_integer() const noexcept
{
	return is_integer() ? &integer_val : nullptr;
}

inline const bool* value::try_boolean() const noexcept
{
	return is_boolean() ? &boolean_val : nullptr;
}

inline const std::vector<value>* value::try_list() const noexcept
{
	return is_list() ? &list_val : nullptr;
}

inline const std::map<std::string, value>* value::try_map() const noexcept
{
	return is_map() ? &map_val : nullptr;
}

inline const std::string& value::as_string() const
{
	require_type(type::string, "value::as_string");
	return string_val;
}

inline int64_t value::as_integer() const
{
	require_type(type::integer, "value::as_integer");
	return integer_val;
}

inline bool value::as_boolean() const
{
	require_type(type::boolean, "value::as_boolean");
	return boolean_val;
}

inline const std::vector<value>& value::as_list() const
{
	require_type(type::list, "value::as_list");
	return list_val;
}

inline const std::map<std::string, value>& value::as_map() const
{
	require_type(type::map, "value::as_map");
	return map_val;
}

inline void value::require_type(type expected, std::string_view accessor) const
{
	if (t == expected) {
		return;
	}

	throw std::logic_error(std::string{accessor} + " called with incompatible value type");
}

} // namespace ramiris

#endif // RAMIRIS_VALUE_H
