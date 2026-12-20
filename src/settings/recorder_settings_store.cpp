/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "settings/recorder_settings.hpp"

#include "sim/xplane_paths.hpp"
#include <fstream>
#include <iterator>

namespace
{
RecorderSettings s_settings;

std::filesystem::path settings_file() { return XPlanePaths::user_directory() / "recorder.cfg"; }
} // namespace

RecorderSettings &RecorderSettingsStore::current() { return s_settings; }

void RecorderSettingsStore::load()
{
    std::ifstream file(settings_file());
    if (!file.is_open())
        return;
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    s_settings = RecorderSettingsText::parse(text);
}

void RecorderSettingsStore::save()
{
    std::error_code error;
    std::filesystem::create_directories(XPlanePaths::user_directory(), error);
    std::ofstream file(settings_file(), std::ios::out | std::ios::trunc);
    if (file.is_open())
        file << RecorderSettingsText::serialize(s_settings);
}
