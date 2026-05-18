// Copyright (c) 2026 Ramiris Authors. Licensed under AGPLv3.

#ifndef RAMIRIS_DYNAMIC_LOADER_H
#define RAMIRIS_DYNAMIC_LOADER_H

#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#if defined(_WIN32)
#	include <windows.h>
#else
#	include <dlfcn.h>
#endif

namespace ramiris {

class dynamic_library {
public:
	dynamic_library() = default;
	explicit dynamic_library(const std::filesystem::path& path);
	dynamic_library(dynamic_library&& other) noexcept;
	dynamic_library& operator=(dynamic_library&& other) noexcept;
	~dynamic_library();

	dynamic_library(const dynamic_library&)            = delete;
	dynamic_library& operator=(const dynamic_library&) = delete;

	static dynamic_library open(const std::filesystem::path& path);

	bool is_open() const noexcept;
	const std::filesystem::path& path() const noexcept;

	void* symbol(std::string_view name) const;
	void close() noexcept;

private:
#if defined(_WIN32)
	using native_handle = HMODULE;
#else
	using native_handle = void*;
#endif

	native_handle handle_ = nullptr;
	std::filesystem::path path_;
};

inline dynamic_library::dynamic_library(const std::filesystem::path& path)
	: path_(path)
{
#if defined(_WIN32)
	handle_ = LoadLibraryW(path.wstring().c_str());
	if (handle_ == nullptr) {
		throw std::runtime_error{"failed to load dynamic library: " + path.string()};
	}
#else
	handle_ = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
	if (handle_ == nullptr) {
		const char* error = dlerror();
		throw std::runtime_error{"failed to load dynamic library '" + path.string() +
		                         "': " + (error == nullptr ? "unknown error" : error)};
	}
#endif
}

inline dynamic_library::dynamic_library(dynamic_library&& other) noexcept
	: handle_(std::exchange(other.handle_, nullptr)),
	  path_(std::move(other.path_))
{
}

inline dynamic_library& dynamic_library::operator=(dynamic_library&& other) noexcept
{
	if (this != &other) {
		close();
		handle_ = std::exchange(other.handle_, nullptr);
		path_   = std::move(other.path_);
	}

	return *this;
}

inline dynamic_library::~dynamic_library()
{
	close();
}

inline dynamic_library dynamic_library::open(const std::filesystem::path& path)
{
	return dynamic_library{path};
}

inline bool dynamic_library::is_open() const noexcept
{
	return handle_ != nullptr;
}

inline const std::filesystem::path& dynamic_library::path() const noexcept
{
	return path_;
}

inline void* dynamic_library::symbol(std::string_view name) const
{
	if (handle_ == nullptr) {
		throw std::logic_error{"cannot read symbol from a closed dynamic library"};
	}

	const std::string symbol_name{name};

#if defined(_WIN32)
	auto* address = reinterpret_cast<void*>(GetProcAddress(handle_, symbol_name.c_str()));
	if (address == nullptr) {
		throw std::runtime_error{"missing symbol '" + symbol_name + "' in '" +
		                         path_.string() + "'"};
	}
	return address;
#else
	dlerror();
	void* address      = dlsym(handle_, symbol_name.c_str());
	const char* error  = dlerror();
	if (error != nullptr) {
		throw std::runtime_error{"missing symbol '" + symbol_name + "' in '" +
		                         path_.string() + "': " + error};
	}
	return address;
#endif
}

inline void dynamic_library::close() noexcept
{
	if (handle_ == nullptr) {
		return;
	}

#if defined(_WIN32)
	FreeLibrary(handle_);
#else
	dlclose(handle_);
#endif
	handle_ = nullptr;
}

} // namespace ramiris

#endif // RAMIRIS_DYNAMIC_LOADER_H
