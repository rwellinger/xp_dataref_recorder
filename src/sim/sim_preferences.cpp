/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "sim/sim_preferences.hpp"

#include "sim/xplane_paths.hpp"
#include "util/preferences_text.hpp"
#include <XPLM/XPLMUtilities.h>
#include <filesystem>
#include <fstream>
#include <iterator>

std::string SimPreferences::flight_model_per_frame()
{
    const std::filesystem::path preferences = XPlanePaths::preferences() / "X-Plane.prf";

    std::ifstream file(preferences);
    if (!file.is_open())
        return {};

    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return PreferencesText::value_of(text, "_fms_per_frame");
}
