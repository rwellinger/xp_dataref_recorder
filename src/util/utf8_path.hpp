/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include <filesystem>
#include <string>

// Paths inside the plugin are UTF-8 strings: XPLM_USE_NATIVE_PATHS hands them over that
// way on every platform. std::filesystem reads a narrow string in the platform's own
// encoding, which on macOS is UTF-8 and on Windows the ANSI code page — so an install
// under C:\Users\Jürg\ pointed nowhere there, and with no profile found the plugin stayed
// silent (#90). Every path a string becomes, and every string a path becomes, goes
// through these two.
inline std::filesystem::path utf8_path(const std::string &utf8)
{
    // u8path is the C++17 way; C++20 deprecates it for char8_t, which this project
    // does not use.
    return std::filesystem::u8path(utf8);
}

inline std::string utf8_string(const std::filesystem::path &path) { return path.generic_u8string(); }
