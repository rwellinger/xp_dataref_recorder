/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include <string>

// Settings X-Plane keeps for itself, read from its preferences file because they have no
// dataref. One place, because both the flight recorder and the rig check want the same
// answer and a second copy of the path would eventually disagree with the first.
namespace SimPreferences
{
// "Flight model per frame", from the Graphics settings. Empty when it cannot be read,
// which every consumer reports as unknown rather than as a number.
//
// It matters enough to read a foreign file for: it sets how often the flight model
// integrates per frame, so it is half of the loop every gain here is measured against —
// and it moves the other half, because the controllers run once per *frame*, not once per
// flight model iteration. It changed from 2 to 4 unnoticed around 2026-09-07 and no
// archived log can say which runs were flown at which.
std::string flight_model_per_frame();
} // namespace SimPreferences
