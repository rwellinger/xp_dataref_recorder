/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

struct ImVec4;

// Text over the sim, drawn by X-Plane's own font, for a pilot who flies with the window
// closed. After xp_pilot's ui_overlay. Two lines, each prefixed with the plugin's name so
// nobody wonders where it came from:
//
//   - a message, for a few seconds: started, stopped, a label, a marker;
//   - a warning, for as long as it is said every frame: the REC badge.
//
// X-Plane pays for a 2-D drawing phase every frame once any plugin has registered for it, so
// the draw callback is registered only while there is something to show (xp_pilot's
// draw_gate). refresh() decides, from the flight loop, never from inside the callback.
namespace ScreenMessage
{
void show(const char *text, float seconds = 4.f);
void warn(const char *text, const ImVec4 &colour);

void refresh();
void stop();
} // namespace ScreenMessage
