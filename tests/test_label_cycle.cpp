/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "recording/label_cycle.hpp"
#include <catch_amalgamated.hpp>

TEST_CASE("labels step and wrap at both ends", "[labels]")
{
    LabelCycle labels;
    CHECK_FALSE(labels.enabled());
    CHECK(labels.current().empty());
    labels.set_values({"none", "hover", "climb"});
    CHECK(labels.current() == "none");
    labels.step(-1);
    CHECK(labels.current() == "climb");
    labels.step(1);
    CHECK(labels.current() == "none");
    CHECK(labels.select("hover"));
    CHECK_FALSE(labels.select("unknown"));
    CHECK(labels.current() == "hover");
}
