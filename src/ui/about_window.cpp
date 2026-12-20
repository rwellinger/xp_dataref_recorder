/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "ui/about_window.hpp"

#include "settings/recorder_settings.hpp"
#include "ui/plugin_window.hpp"
#include <wellys_about.hpp>

namespace
{
constexpr int kWidth  = 520;
constexpr int kHeight = 380;

PluginWindow s_window;

// What ships inside the .xpl, as in THIRD-PARTY-NOTICES.md; Catch2 is test-only and stays out.
const WellysAbout::PluginInfo &plugin_info()
{
    static const WellysAbout::PluginInfo info{
        "Welly's Dataref Recorder",
        XP_DATAREF_RECORDER_VERSION,
        "Copyright (c) 2026 thWelly.",
        "MIT License (see LICENSE). Provided as is, without any warranty.",
        {
            {"Dear ImGui", "MIT"},
            {"nlohmann/json", "MIT"},
            {"X-Plane SDK", "Laminar Research SDK License"},
        },
    };
    return info;
}

// The photo is uploaded on the first frame: it needs the GL context of a draw callback.
void draw_contents() { WellysAbout::draw_content(plugin_info(), WellysAbout::photo_texture()); }
} // namespace

void AboutWindow::init()
{
    s_window.create("Dataref Recorder - About", "##recorder_about", kWidth, kHeight, WindowGeometry{},
                    RecorderSettingsStore::current().ui_scale, draw_contents);
}

void AboutWindow::stop()
{
    s_window.destroy();
    WellysAbout::release_photo();
}

void AboutWindow::toggle() { s_window.toggle(); }

void AboutWindow::set_ui_scale(float scale) { s_window.set_ui_scale(scale); }
