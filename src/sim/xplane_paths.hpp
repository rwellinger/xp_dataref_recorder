/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include "util/utf8_path.hpp"
#include <XPLM/XPLMPlugin.h>
#include <XPLM/XPLMUtilities.h>
#include <filesystem>

// Where things are. One place, read through utf8_path(): the SDK returns UTF-8, which a
// std::filesystem::path built from the raw string misreads on Windows.
namespace XPlanePaths
{
inline std::filesystem::path root()
{
    char system_path[2048] = {};
    XPLMGetSystemPath(system_path);
    return utf8_path(system_path);
}

// The plugin's own folder, asked of the SDK: under XPLaunch the plugin is not in
// Resources/plugins itself but linked there. The .xpl sits in <folder>/mac_x64/ or win_x64/.
inline std::filesystem::path plugin()
{
    char path[2048] = {};
    XPLMGetPluginInfo(XPLMGetMyID(), nullptr, path, nullptr, nullptr);
    return utf8_path(path).parent_path().parent_path();
}

// X-Plane's preferences folder: XPLMGetPrefsPath names a file inside it.
inline std::filesystem::path preferences()
{
    char prefs_file[2048] = {};
    XPLMGetPrefsPath(prefs_file);
    return utf8_path(prefs_file).parent_path();
}

// Shipped with the plugin, replaced by every update.
inline std::filesystem::path shipped_configs() { return plugin() / "configs"; }

// The pilot's: configs written for a question, and recorder.cfg. Never touched by an update.
inline std::filesystem::path user_directory() { return preferences() / "xp_dataref_recorder"; }

// Where the logs go.
inline std::filesystem::path output() { return root() / "Output" / "xp_dataref_recorder"; }
} // namespace XPlanePaths
