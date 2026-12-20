/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "config/config_library.hpp"
#include <catch_amalgamated.hpp>

// What ships has to load: a config with an error cannot be recorded with, and the pilot would
// find out in the sim.
TEST_CASE("every shipped config parses without errors", "[shipped]")
{
    ConfigLibrary library;
    library.load(XP_DATAREF_RECORDER_CONFIG_DIR, "");
    REQUIRE_FALSE(library.entries().empty());
    for (const ConfigEntry &entry : library.entries())
    {
        INFO(entry.name);
        for (const std::string &error : entry.parsed.errors)
            INFO(error);
        CHECK(entry.parsed.ok());
    }
}
