/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

// The one window: which config, what it resolved, start and stop, marker and label.
namespace RecorderWindow
{
void init();
void stop();
void toggle();
void sync_visibility();
} // namespace RecorderWindow
