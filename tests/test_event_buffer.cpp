/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "recording/event_buffer.hpp"
#include <catch_amalgamated.hpp>

TEST_CASE("events of one frame are joined, not replaced", "[events]")
{
    EventBuffer buffer;
    CHECK(buffer.take().empty());
    buffer.add("ASSIST yaw off");
    buffer.add("");
    buffer.add("reposition");
    CHECK(buffer.take() == "ASSIST yaw off; reposition");
    CHECK(buffer.empty());
}

TEST_CASE("a line break cannot end the CSV row", "[events]")
{
    EventBuffer buffer;
    buffer.add("two\nlines\r");
    CHECK(buffer.take() == "two lines ");
}
