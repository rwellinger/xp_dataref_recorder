/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "util/preferences_text.hpp"
#include <catch_amalgamated.hpp>

TEST_CASE("a preferences value is read, and a missing one stays empty", "[preferences]")
{
    // An excerpt of a real X-Plane.prf, line order and neighbours included. The two _fms
    // keys sit close together in the real file and that is the whole reason this is
    // matched on the full key.
    const std::string preferences = "_window_width 1920\n"
                                    "_fms_per_frame 4\n"
                                    "_use_fms_alt 0\n"
                                    "_shadow_res 2\n";

    REQUIRE(PreferencesText::value_of(preferences, "_fms_per_frame") == "4");
    REQUIRE(PreferencesText::value_of(preferences, "_use_fms_alt") == "0");

    // Absent means empty, never a guess: the flight log leaves the line out entirely, so
    // "unknown" has to be the one answer that is true when it is given.
    REQUIRE(PreferencesText::value_of(preferences, "_fms_per_frame_extra").empty());
    REQUIRE(PreferencesText::value_of(preferences, "").empty());
    REQUIRE(PreferencesText::value_of("", "_fms_per_frame").empty());
}

TEST_CASE("a prefix of a key does not answer for it", "[preferences]")
{
    // The failure this prevents is silent and plausible: reading 0 from _use_fms_alt and
    // reporting it as the flight model setting would say the sim integrates zero times
    // per frame, which no reader would question because the line looks normal.
    const std::string preferences = "_fms_per_frame_other 9\n"
                                    "_fms_per_frame 2\n";

    REQUIRE(PreferencesText::value_of(preferences, "_fms_per_frame") == "2");
    REQUIRE(PreferencesText::value_of(preferences, "_fms").empty());
}

TEST_CASE("a key with nothing after it is unknown, not zero", "[preferences]")
{
    REQUIRE(PreferencesText::value_of("_fms_per_frame \n", "_fms_per_frame").empty());
    REQUIRE(PreferencesText::value_of("_fms_per_frame", "_fms_per_frame").empty());
    REQUIRE(PreferencesText::value_of("_fms_per_frame  3  \n", "_fms_per_frame") == "3");
}
