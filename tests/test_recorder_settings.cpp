/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "settings/recorder_settings.hpp"
#include <catch_amalgamated.hpp>

TEST_CASE("settings survive a round trip", "[settings]")
{
    RecorderSettings settings;
    settings.config          = "heli_assistent";
    settings.label           = "hover";
    settings.ui_scale        = 1.2f;
    settings.screen_messages = false;
    settings.rec_badge       = false;
    settings.window          = WindowGeometry{10, 500, 400, 100, true, true};

    const RecorderSettings read = RecorderSettingsText::parse(RecorderSettingsText::serialize(settings));
    CHECK(read.config == "heli_assistent");
    CHECK(read.label == "hover");
    CHECK(read.ui_scale == Catch::Approx(1.2f));
    CHECK_FALSE(read.screen_messages);
    CHECK_FALSE(read.rec_badge);
    CHECK(read.window.valid);
    CHECK(read.window.visible);
    CHECK(read.window.left == 10);
    CHECK(read.window.top == 500);
    CHECK(read.window.right == 400);
    CHECK(read.window.bottom == 100);
}

TEST_CASE("an unknown or broken line is skipped, a scale clamped", "[settings]")
{
    const RecorderSettings read =
        RecorderSettingsText::parse("future_key = 3\nui_scale = 9\nrec_badge = maybe\nno equals sign\n");
    CHECK(read.ui_scale == Catch::Approx(2.0f));
    CHECK(read.rec_badge);
    CHECK_FALSE(read.window.valid);
}
