/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include <string>

struct WindowGeometry
{
    int  left    = 0;
    int  top     = 0;
    int  right   = 0;
    int  bottom  = 0;
    bool visible = false;
    bool valid   = false;
};

// What outlives a session: which config was chosen, the label it was left on, the window.
// One "key = value" per line in recorder.cfg; an unknown or unreadable line is skipped, so a
// file from a newer version still loads.
struct RecorderSettings
{
    std::string config;
    std::string label;
    float       ui_scale = 0.85f;
    // Said over the sim for a few seconds: started, stopped, marker, label. On a button with
    // the window closed there is no other way to know the recorder heard.
    bool screen_messages = true;
    // "REC 01:23 hover" over the sim for as long as a recording runs.
    bool           rec_badge = true;
    WindowGeometry window;
};

namespace RecorderSettingsText
{
RecorderSettings parse(const std::string &text);
std::string      serialize(const RecorderSettings &settings);
} // namespace RecorderSettingsText

// The settings of this session, loaded from and saved to the preferences folder.
namespace RecorderSettingsStore
{
RecorderSettings &current();
void              load();
void              save();
} // namespace RecorderSettingsStore
