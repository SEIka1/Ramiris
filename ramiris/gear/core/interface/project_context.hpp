// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_PROJECT_CONTEXT_H
#define RAMIRIS_PROJECT_CONTEXT_H

#include "value.hpp"

#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace ramiris {

class project_context {
public:
	enum class file_overwrite_policy {
		fail_if_exists,
		overwrite_existing
	};

	struct dependency {
		std::string name;
		std::string version;
		std::string package_manager;

		dependency() = default;
		dependency(std::string_view n, std::string_view v, std::string_view pm = {});
	};

	struct generated_file {
		std::string path;
		std::string template_name;
		std::string content;
		bool has_inline_content = false;
		std::map<std::string, value> variables;

		generated_file() = default;
		generated_file(std::string_view p, std::string_view t);
		generated_file(std::string_view p, std::string_view t,
		               const std::map<std::string, value>& vars);
		static generated_file inline_content_file(std::string_view p,
		                                          std::string_view c);
	};

	struct post_command {
		std::string command;
		std::string directory;

		post_command() = default;
		post_command(std::string_view cmd, std::string_view dir = {});
	};

	struct plugin_command {
		std::string category;
		std::string plugin;
		std::string action = "generate";
		std::map<std::string, value> args;

		plugin_command() = default;
		plugin_command(std::string_view cat, std::string_view name,
		               std::string_view act = "generate",
		               const std::map<std::string, value>& command_args = {});
	};

	const std::string& project_name() const noexcept;
	void set_project_name(std::string_view name);

	const std::string& project_version() const noexcept;
	void set_project_version(std::string_view version);

	const std::string& description() const noexcept;
	void set_description(std::string_view desc);

	const std::string& author() const noexcept;
	void set_author(std::string_view name);

	const std::string& license() const noexcept;
	void set_license(std::string_view lic);

		const std::string& output_dir() const noexcept;
		void set_output_dir(std::string_view dir);
		const std::string& template_root() const noexcept;
		void set_template_root(std::string_view dir);
		file_overwrite_policy overwrite_policy() const noexcept;
		void set_overwrite_policy(file_overwrite_policy policy) noexcept;
		bool overwrite_existing_files() const noexcept;

	const std::string& language() const noexcept;
	void set_language(std::string_view lang);

	bool debug_mode() const noexcept;
	void set_debug_mode(bool enabled) noexcept;

	const std::vector<dependency>& dependencies() const noexcept;
	void add_dependency(std::string_view name, std::string_view version,
	                    std::string_view pm = {});

	const std::vector<generated_file>& files_to_generate() const noexcept;
	void add_file(std::string_view path, std::string_view template_name);
	void add_file_with_vars(std::string_view path, std::string_view template_name,
	                        const std::map<std::string, value>& vars);
	void add_file_content(std::string_view path, std::string_view content);

	const std::vector<std::string>& directories() const noexcept;
	void create_directory(std::string_view path);

	const std::vector<post_command>& post_commands() const noexcept;
	void add_post_command(std::string_view cmd, std::string_view dir = {});

	const std::vector<plugin_command>& plugin_commands() const noexcept;
	void add_plugin_command(std::string_view category, std::string_view plugin_name,
	                        std::string_view action = "generate",
	                        const std::map<std::string, value>& args = {});
	const plugin_command* current_plugin_command() const noexcept;
	void set_current_plugin_command(const plugin_command& command);
	void clear_current_plugin_command() noexcept;
	const std::map<std::string, value>& command_args() const noexcept;
	const value* try_command_arg(std::string_view key) const noexcept;
	value get_command_arg(std::string_view key) const;
	bool has_command_arg(std::string_view key) const noexcept;

	void set_selected(std::string_view category, std::string_view plugin_name);
	std::string get_selected(std::string_view category) const;

		void set_variable(std::string_view key, const value& val);
		const std::map<std::string, value>& variables() const noexcept;
		value get_variable(std::string_view key) const;
		bool has_variable(std::string_view key) const;

private:
	std::string project_name_;
	std::string project_version_;
	std::string description_;
	std::string author_;
		std::string license_;
		std::string output_dir_ = ".";
		std::string template_root_ = "templates";
		std::string language_   = "cpp";
	bool debug_mode_        = true;
	file_overwrite_policy overwrite_policy_ =
		file_overwrite_policy::fail_if_exists;

	std::vector<dependency> dependencies_;
	std::vector<generated_file> files_;
	std::vector<std::string> directories_;
	std::vector<post_command> post_commands_;
	std::vector<plugin_command> plugin_commands_;
	plugin_command current_plugin_command_;
	bool has_current_plugin_command_ = false;
	std::map<std::string, std::string> selected_plugins_;
	std::map<std::string, value> variables_;
};

inline project_context::dependency::dependency(std::string_view n, std::string_view v,
                                               std::string_view pm)
	: name(n), version(v), package_manager(pm)
{
}

inline project_context::generated_file::generated_file(std::string_view p, std::string_view t)
	: path(p), template_name(t)
{
}

inline project_context::generated_file::generated_file(
	std::string_view p, std::string_view t, const std::map<std::string, value>& vars)
	: path(p), template_name(t), variables(vars)
{
}

inline project_context::generated_file
project_context::generated_file::inline_content_file(std::string_view p,
                                                     std::string_view c)
{
	generated_file file;
	file.path               = std::string{p};
	file.content            = std::string{c};
	file.has_inline_content = true;
	return file;
}

inline project_context::post_command::post_command(std::string_view cmd, std::string_view dir)
	: command(cmd), directory(dir)
{
}

inline project_context::plugin_command::plugin_command(std::string_view cat,
                                                       std::string_view name,
                                                       std::string_view act,
                                                       const std::map<std::string, value>& command_args)
	: category(cat), plugin(name), action(act), args(command_args)
{
}

inline const std::string& project_context::project_name() const noexcept
{
	return project_name_;
}

inline void project_context::set_project_name(std::string_view name)
{
	project_name_ = std::string{name};
}

inline const std::string& project_context::project_version() const noexcept
{
	return project_version_;
}

inline void project_context::set_project_version(std::string_view version)
{
	project_version_ = std::string{version};
}

inline const std::string& project_context::description() const noexcept
{
	return description_;
}

inline void project_context::set_description(std::string_view desc)
{
	description_ = std::string{desc};
}

inline const std::string& project_context::author() const noexcept
{
	return author_;
}

inline void project_context::set_author(std::string_view name)
{
	author_ = std::string{name};
}

inline const std::string& project_context::license() const noexcept
{
	return license_;
}

inline void project_context::set_license(std::string_view lic)
{
	license_ = std::string{lic};
}

inline const std::string& project_context::output_dir() const noexcept
{
	return output_dir_;
}

inline void project_context::set_output_dir(std::string_view dir)
{
	output_dir_ = std::string{dir};
}

inline const std::string& project_context::template_root() const noexcept
{
	return template_root_;
}

inline void project_context::set_template_root(std::string_view dir)
{
	template_root_ = std::string{dir};
}

inline project_context::file_overwrite_policy project_context::overwrite_policy() const
	noexcept
{
	return overwrite_policy_;
}

inline void project_context::set_overwrite_policy(file_overwrite_policy policy) noexcept
{
	overwrite_policy_ = policy;
}

inline bool project_context::overwrite_existing_files() const noexcept
{
	return overwrite_policy_ == file_overwrite_policy::overwrite_existing;
}

inline const std::string& project_context::language() const noexcept
{
	return language_;
}

inline void project_context::set_language(std::string_view lang)
{
	language_ = std::string{lang};
}

inline bool project_context::debug_mode() const noexcept
{
	return debug_mode_;
}

inline void project_context::set_debug_mode(bool enabled) noexcept
{
	debug_mode_ = enabled;
}

inline const std::vector<project_context::dependency>& project_context::dependencies() const
	noexcept
{
	return dependencies_;
}

inline void project_context::add_dependency(std::string_view name, std::string_view version,
                                            std::string_view pm)
{
	dependencies_.emplace_back(name, version, pm);
}

inline const std::vector<project_context::generated_file>&
project_context::files_to_generate() const noexcept
{
	return files_;
}

inline void project_context::add_file(std::string_view path, std::string_view template_name)
{
	files_.emplace_back(path, template_name);
}

inline void project_context::add_file_with_vars(
	std::string_view path, std::string_view template_name,
	const std::map<std::string, value>& vars)
{
	files_.emplace_back(path, template_name, vars);
}

inline void project_context::add_file_content(std::string_view path,
                                              std::string_view content)
{
	files_.push_back(generated_file::inline_content_file(path, content));
}

inline const std::vector<std::string>& project_context::directories() const noexcept
{
	return directories_;
}

inline void project_context::create_directory(std::string_view path)
{
	directories_.emplace_back(path);
}

inline const std::vector<project_context::post_command>& project_context::post_commands() const
	noexcept
{
	return post_commands_;
}

inline void project_context::add_post_command(std::string_view cmd, std::string_view dir)
{
	post_commands_.emplace_back(cmd, dir);
}

inline const std::vector<project_context::plugin_command>&
project_context::plugin_commands() const noexcept
{
	return plugin_commands_;
}

inline void project_context::add_plugin_command(std::string_view category,
                                                std::string_view plugin_name,
                                                std::string_view action,
                                                const std::map<std::string, value>& args)
{
	plugin_commands_.emplace_back(category, plugin_name, action, args);
}

inline const project_context::plugin_command*
project_context::current_plugin_command() const noexcept
{
	return has_current_plugin_command_ ? &current_plugin_command_ : nullptr;
}

inline void project_context::set_current_plugin_command(const plugin_command& command)
{
	current_plugin_command_     = command;
	has_current_plugin_command_ = true;
}

inline void project_context::clear_current_plugin_command() noexcept
{
	current_plugin_command_     = plugin_command{};
	has_current_plugin_command_ = false;
}

inline const std::map<std::string, value>& project_context::command_args() const noexcept
{
	static const std::map<std::string, value> empty_args;
	return has_current_plugin_command_ ? current_plugin_command_.args : empty_args;
}

inline const value* project_context::try_command_arg(std::string_view key) const noexcept
{
	const auto& args = command_args();
	const auto it    = args.find(std::string{key});
	return it == args.end() ? nullptr : &it->second;
}

inline value project_context::get_command_arg(std::string_view key) const
{
	const value* arg = try_command_arg(key);
	return arg == nullptr ? value{} : *arg;
}

inline bool project_context::has_command_arg(std::string_view key) const noexcept
{
	return try_command_arg(key) != nullptr;
}

inline void project_context::set_selected(std::string_view category, std::string_view plugin_name)
{
	selected_plugins_[std::string{category}] = std::string{plugin_name};
}

inline std::string project_context::get_selected(std::string_view category) const
{
	const auto it = selected_plugins_.find(std::string{category});
	return it != selected_plugins_.end() ? it->second : std::string{};
}

inline void project_context::set_variable(std::string_view key, const value& val)
{
	variables_[std::string{key}] = val;
}

inline const std::map<std::string, value>& project_context::variables() const noexcept
{
	return variables_;
}

inline value project_context::get_variable(std::string_view key) const
{
	const auto it = variables_.find(std::string{key});
	return it != variables_.end() ? it->second : value{};
}

inline bool project_context::has_variable(std::string_view key) const
{
	return variables_.find(std::string{key}) != variables_.end();
}

} // namespace ramiris

#endif // RAMIRIS_PROJECT_CONTEXT_H
