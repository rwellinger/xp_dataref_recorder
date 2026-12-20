/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include <string>

// X-Plane's own preferences format: one "key value" per line.
//
// Read rather than ignored because some settings that change what we measure have no
// dataref at all. "Flight model per frame" is the one that forced this: it sets how often
// the flight model integrates per frame, so it is half of the loop every gain in this
// project is measured against, and a search over all 7806 datarefs of a running 12.4.4
// found nothing for it. It changed from 2 to 4 unnoticed around 2026-09-07, and the
// archive cannot say which runs were flown at which.
//
// Split from the file handling so the parsing can be tested: a silent parse failure looks
// exactly like "the setting is unknown", which is the one answer that must be true when
// it is given.
namespace PreferencesText
{
// The value of `key`, or empty when the key is absent or carries nothing.
//
// Matched on the whole key followed by a space, so a longer key that merely starts the
// same way cannot answer for it — X-Plane has both `_fms_per_frame` and `_use_fms_alt`,
// and prefix matching on `_fms` would pick whichever came first.
std::string value_of(const std::string &text, const std::string &key);
} // namespace PreferencesText
