/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

// The developer page shared by all of thWelly's plugins (xp_wellys_about), completed with
// this plugin's version, licence and third-party components. Opened from the plugin menu
// ("About..."), in a window and ImGui context of its own.
namespace AboutWindow
{
void init();

// Frees the photo texture too, so call it while X-Plane's GL context is still alive.
void stop();

void toggle();

void set_ui_scale(float scale);
} // namespace AboutWindow
