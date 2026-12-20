/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "recording/sample_clock.hpp"
#include <catch_amalgamated.hpp>

TEST_CASE("rate 0 takes every frame", "[clock]")
{
    SampleClock clock;
    for (int i = 0; i < 5; ++i)
        CHECK(clock.due(0.016));
}

TEST_CASE("10 Hz at 30 fps averages 10 rows a second", "[clock]")
{
    SampleClock clock(10.0);
    int         rows = 0;
    for (int frame = 0; frame < 300; ++frame)
        rows += clock.due(1.0 / 30.0) ? 1 : 0;
    CHECK(rows >= 99);
    CHECK(rows <= 100);
}

TEST_CASE("a stall does not cause a burst", "[clock]")
{
    SampleClock clock(10.0);
    CHECK(clock.due(5.0));
    int rows = 0;
    for (int frame = 0; frame < 3; ++frame)
        rows += clock.due(0.01) ? 1 : 0;
    CHECK(rows <= 1);
}
