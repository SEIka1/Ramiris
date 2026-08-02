// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_PROJECT_WRITER_H
#define RAMIRIS_PROJECT_WRITER_H

#include "ramiris/gear/core/interface/project_context.hpp"
#include "ramiris/gear/template-engine/template_engine.hpp"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#if defined(_WIN32)
#	ifndef NOMINMAX
#		define NOMINMAX
#	endif
#	include <windows.h>
#else
#	include <fcntl.h>
#	include <sys/stat.h>
#	include <sys/types.h>
#	include <unistd.h>
#endif

namespace ramiris {

class project_writer {
public:
	static void write(const project_context& context);

private:
	static std::filesystem::path safe_relative_path(std::string_view path);
		static void ensure_directory(const std::filesystem::path& root,
		                             const std::filesystem::path& relative);
		static std::filesystem::path resolve_template_path(
			const project_context& context,
			std::string_view template_name);
		static std::string read_template(const project_context& context,
		                                 std::string_view template_name);
		static template_engine::variables template_variables(
			const project_context& context,
			const project_context::generated_file& file);
		static void write_file_no_follow(const std::filesystem::path& path,
		                                 std::string_view content,
		                                 bool overwrite);
	static std::runtime_error file_error(const std::filesystem::path& path,
	                                     std::string_view message);
};

inline void project_writer::write(const project_context& context)
{
	const std::filesystem::path root = context.output_dir();
	ensure_directory(root, {});

	for (const std::string& directory : context.directories()) {
		ensure_directory(root, safe_relative_path(directory));
	}

	for (const project_context::generated_file& file : context.files_to_generate()) {
		const std::filesystem::path relative_path = safe_relative_path(file.path);
		const std::filesystem::path output_path   = root / relative_path;
		ensure_directory(root, relative_path.parent_path());

		const std::string content =
			file.has_inline_content
				? file.content
				: template_engine::render(read_template(context, file.template_name),
				                          template_variables(context, file));

		write_file_no_follow(output_path, content,
		                     context.overwrite_existing_files());
	}
}

inline std::filesystem::path project_writer::safe_relative_path(std::string_view path)
{
	const std::filesystem::path relative_path{path};
	if (relative_path.empty() || relative_path.is_absolute()) {
		throw std::runtime_error{"generated path must be relative: " +
		                         relative_path.string()};
	}

	const std::filesystem::path normalized = relative_path.lexically_normal();
	for (const std::filesystem::path& part : normalized) {
		if (part == "..") {
			throw std::runtime_error{"generated path cannot leave output directory: " +
			                         relative_path.string()};
		}
	}

	return normalized;
}

inline void project_writer::ensure_directory(const std::filesystem::path& root,
                                             const std::filesystem::path& relative)
{
	if (!std::filesystem::exists(root)) {
		std::filesystem::create_directories(root);
	}

	const std::filesystem::file_status root_status =
		std::filesystem::symlink_status(root);
	if (std::filesystem::is_symlink(root_status)) {
		throw file_error(root, "output directory must not be a symlink");
	}
	if (!std::filesystem::is_directory(root_status)) {
		throw file_error(root, "output path is not a directory");
	}

	std::filesystem::path current = root;
	for (const std::filesystem::path& part : relative) {
		if (part.empty() || part == ".") {
			continue;
		}

		current /= part;
		const std::filesystem::file_status status =
			std::filesystem::symlink_status(current);
		if (std::filesystem::exists(status)) {
			if (std::filesystem::is_symlink(status)) {
				throw file_error(current, "generated directory path must not contain symlinks");
			}
			if (!std::filesystem::is_directory(status)) {
				throw file_error(current, "generated directory path is not a directory");
			}
			continue;
		}

		std::filesystem::create_directory(current);
	}
}

inline std::filesystem::path project_writer::resolve_template_path(
	const project_context& context,
	std::string_view template_name)
{
	if (template_name.empty()) {
		throw std::runtime_error{"template name cannot be empty"};
	}

	const std::filesystem::path requested{template_name};
	if (requested.is_absolute()) {
		return requested;
	}

	std::vector<std::filesystem::path> candidates;
	const std::filesystem::path template_root{context.template_root()};
	candidates.push_back(template_root / context.language() / requested);
	candidates.push_back(template_root / "common" / requested);
	candidates.push_back(template_root / requested);
	candidates.push_back(requested);

	for (const std::filesystem::path& candidate : candidates) {
		std::error_code ec;
		if (std::filesystem::is_regular_file(candidate, ec)) {
			return candidate;
		}
	}

	throw std::runtime_error{"template was not found: " + std::string{template_name}};
}

inline std::string project_writer::read_template(const project_context& context,
                                                 std::string_view template_name)
{
	const std::filesystem::path path = resolve_template_path(context, template_name);
	std::ifstream input{path};
	if (!input) {
		throw file_error(path, "failed to open template");
	}

	return std::string{std::istreambuf_iterator<char>{input},
	                   std::istreambuf_iterator<char>{}};
}

inline template_engine::variables project_writer::template_variables(
	const project_context& context,
	const project_context::generated_file& file)
{
	template_engine::variables vars = context.variables();
	vars["project"] = value{std::map<std::string, value>{
		{"name", value{std::string_view{context.project_name()}}},
		{"version", value{std::string_view{context.project_version()}}},
		{"description", value{std::string_view{context.description()}}},
		{"author", value{std::string_view{context.author()}}},
		{"license", value{std::string_view{context.license()}}},
		{"language", value{std::string_view{context.language()}}},
	}};

	for (const auto& [key, val] : file.variables) {
		vars[key] = val;
	}

	return vars;
}

inline void project_writer::write_file_no_follow(const std::filesystem::path& path,
                                                 std::string_view content,
                                                 bool overwrite)
{
	const std::filesystem::file_status status = std::filesystem::symlink_status(path);
	if (std::filesystem::is_symlink(status)) {
		throw file_error(path, "refusing to write through a symlink");
	}
	if (std::filesystem::exists(status) && !std::filesystem::is_regular_file(status)) {
		throw file_error(path, "generated file path exists and is not a regular file");
	}
	if (std::filesystem::exists(status) && !overwrite) {
		throw file_error(path, "generated file already exists; pass --overwrite to replace it");
	}

#if defined(_WIN32)
	const DWORD creation_disposition = overwrite ? CREATE_ALWAYS : CREATE_NEW;
	HANDLE handle = CreateFileW(path.wstring().c_str(),
	                            GENERIC_WRITE,
	                            0,
	                            nullptr,
	                            creation_disposition,
	                            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT,
	                            nullptr);
	if (handle == INVALID_HANDLE_VALUE) {
		throw file_error(path, "failed to open generated file for writing");
	}

	const char* cursor       = content.data();
	std::size_t bytes_left   = content.size();
	while (bytes_left != 0) {
		const DWORD chunk_size = static_cast<DWORD>(
			std::min<std::size_t>(bytes_left, 1u << 20u));
		DWORD bytes_written = 0;
		if (WriteFile(handle, cursor, chunk_size, &bytes_written, nullptr) == 0) {
			CloseHandle(handle);
			throw file_error(path, "failed to write generated file");
		}
		if (bytes_written == 0) {
			CloseHandle(handle);
			throw file_error(path, "failed to make progress while writing generated file");
		}
		cursor += bytes_written;
		bytes_left -= bytes_written;
	}

	if (CloseHandle(handle) == 0) {
		throw file_error(path, "failed to close generated file");
	}
#else
	int flags = O_WRONLY | O_CREAT | O_CLOEXEC | O_NOFOLLOW;
	flags |= overwrite ? O_TRUNC : O_EXCL;

	const int fd = ::open(path.c_str(), flags, 0666);
	if (fd == -1) {
		if (errno == EEXIST) {
			throw file_error(path, "generated file already exists; pass --overwrite to replace it");
		}
		if (errno == ELOOP) {
			throw file_error(path, "refusing to write through a symlink");
		}
		throw file_error(path, std::strerror(errno));
	}

	const char* cursor      = content.data();
	std::size_t bytes_left  = content.size();
	while (bytes_left != 0) {
		const std::size_t chunk_size = std::min<std::size_t>(bytes_left, 1u << 20u);
		const ssize_t bytes_written = ::write(fd, cursor, chunk_size);
		if (bytes_written == -1) {
			const int saved_errno = errno;
			::close(fd);
			throw file_error(path, std::strerror(saved_errno));
		}
		if (bytes_written == 0) {
			::close(fd);
			throw file_error(path, "failed to make progress while writing generated file");
		}
		cursor += bytes_written;
		bytes_left -= static_cast<std::size_t>(bytes_written);
	}

	if (::close(fd) == -1) {
		throw file_error(path, std::strerror(errno));
	}
#endif
}

inline std::runtime_error project_writer::file_error(
	const std::filesystem::path& path,
	std::string_view message)
{
	return std::runtime_error{std::string{message} + ": " + path.string()};
}

} // namespace ramiris

#endif // RAMIRIS_PROJECT_WRITER_H
