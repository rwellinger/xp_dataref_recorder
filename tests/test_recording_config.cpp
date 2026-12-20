/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "config/recording_config.hpp"
#include <catch_amalgamated.hpp>

namespace
{
bool mentions(const ConfigParseResult &result, const std::string &text)
{
    for (const std::string &error : result.errors)
    {
        if (error.find(text) != std::string::npos)
            return true;
    }
    return false;
}
} // namespace

TEST_CASE("a complete config is read as written", "[config]")
{
    const char             *json   = R"({
        // comments are allowed: a config is written by hand
        "name": "port_check",
        "description": "XP11 port",
        "file_prefix": "heli_log",
        "rate_hz": 20,
        "labels": { "column": "manoeuvre", "values": ["none", "hover"] },
        "metadata": [ { "key": "icao", "dataref": "sim/aircraft/view/acf_ICAO", "type": "bytes" } ],
        "columns": [
            { "column": "pitch", "dataref": "sim/flightmodel/position/theta", "precision": 2, "comment": "why" },
            { "column": "rpm", "dataref": "sim/cockpit2/engine/indicators/prop_speed_rpm", "index": 0, "type": "float" }
        ]
    })";
    const ConfigParseResult result = parse_recording_config(json, "file_stem");
    REQUIRE(result.ok());
    const RecordingConfig &config = result.config;
    CHECK(config.name == "port_check");
    CHECK(config.description == "XP11 port");
    CHECK(config.file_prefix == "heli_log");
    CHECK(config.rate_hz == 20.0);
    CHECK(config.labels.column == "manoeuvre");
    CHECK(config.labels.values == std::vector<std::string>{"none", "hover"});
    REQUIRE(config.metadata.size() == 1);
    CHECK(config.metadata[0].type == ValueType::Bytes);
    REQUIRE(config.columns.size() == 2);
    CHECK(config.columns[0].precision == 2);
    CHECK(config.columns[0].index == -1);
    CHECK(config.columns[1].index == 0);
    CHECK(config.columns[1].type == ValueType::Float);
    CHECK(all_column_names(config) ==
          std::vector<std::string>{"seconds", "delta_seconds", "paused", "event", "manoeuvre", "pitch", "rpm"});
}

TEST_CASE("defaults: name from the file, prefix from the name, every frame, no labels", "[config]")
{
    const ConfigParseResult result =
        parse_recording_config(R"({"columns": [{"column": "a", "dataref": "sim/x"}]})", "my_config");
    REQUIRE(result.ok());
    CHECK(result.config.name == "my_config");
    CHECK(result.config.file_prefix == "my_config");
    CHECK(result.config.rate_hz == 0.0);
    CHECK_FALSE(result.config.labels.enabled());
    CHECK(result.config.columns[0].precision == 5);
    CHECK(all_column_names(result.config) ==
          std::vector<std::string>{"seconds", "delta_seconds", "paused", "event", "a"});
}

TEST_CASE("a typo is an error, not a silent default", "[config]")
{
    const ConfigParseResult top =
        parse_recording_config(R"({"colums": [], "columns": [{"column": "a", "dataref": "sim/x"}]})", "c");
    CHECK(mentions(top, "unknown key \"colums\""));

    const ConfigParseResult column =
        parse_recording_config(R"({"columns": [{"column": "a", "dataref": "sim/x", "precison": 2}]})", "c");
    CHECK(mentions(column, "columns[0]: unknown key \"precison\""));
}

TEST_CASE("what a config must not do", "[config]")
{
    CHECK(mentions(parse_recording_config("{ not json", "c"), "not valid JSON"));
    CHECK(mentions(parse_recording_config("[]", "c"), "top level must be an object"));
    CHECK(mentions(parse_recording_config("{}", "c"), "at least one column"));
    CHECK(mentions(parse_recording_config(R"({"columns": [{"dataref": "sim/x"}]})", "c"), "\"column\" is missing"));
    CHECK(mentions(parse_recording_config(R"({"columns": [{"column": "a"}]})", "c"), "\"dataref\" is missing"));
    CHECK(mentions(parse_recording_config(R"({"columns": [{"column": "a,b", "dataref": "sim/x"}]})", "c"),
                   "not a plain name"));
    CHECK(mentions(parse_recording_config(R"({"columns": [{"column": "a", "dataref": "sim/x", "index": -1}]})", "c"),
                   "must not be negative"));
    CHECK(
        mentions(parse_recording_config(R"({"columns": [{"column": "a", "dataref": "sim/x", "precision": 12}]})", "c"),
                 "\"precision\" must be 0 to 9"));
    CHECK(mentions(parse_recording_config(R"({"columns": [{"column": "a", "dataref": "sim/x", "index": 1.5}]})", "c"),
                   "whole number"));
    CHECK(mentions(parse_recording_config(R"({"columns": [{"column": "a", "dataref": "sim/x", "type": "str"}]})", "c"),
                   "\"type\" must be"));
    CHECK(mentions(parse_recording_config(
                       R"({"columns": [{"column": "a", "dataref": "sim/x", "type": "bytes", "index": 0}]})", "c"),
                   "read whole"));
    CHECK(mentions(parse_recording_config(R"({"rate_hz": -1, "columns": [{"column": "a", "dataref": "sim/x"}]})", "c"),
                   "rate_hz"));
    CHECK(mentions(
        parse_recording_config(R"({"labels": {"values": []}, "columns": [{"column": "a", "dataref": "sim/x"}]})", "c"),
        "non-empty array"));
    CHECK(mentions(parse_recording_config(R"({"columns": [{"column": "a", "dataref": "sim/x"}]})", "bad name"),
                   "not a plain name"));
}

TEST_CASE("a column name is used once, the built-ins included", "[config]")
{
    CHECK(
        mentions(parse_recording_config(
                     R"({"columns": [{"column": "a", "dataref": "sim/x"}, {"column": "a", "dataref": "sim/y"}]})", "c"),
                 "\"a\" appears twice"));
    CHECK(mentions(parse_recording_config(R"({"columns": [{"column": "event", "dataref": "sim/x"}]})", "c"),
                   "\"event\" appears twice"));
    CHECK(mentions(parse_recording_config(R"({"labels": {"column": "a", "values": ["x"]},
                                              "columns": [{"column": "a", "dataref": "sim/x"}]})",
                                          "c"),
                   "\"a\" appears twice"));
    CHECK(mentions(
        parse_recording_config(R"({"metadata": [{"key": "k", "dataref": "sim/x"}, {"key": "k", "dataref": "sim/y"}],
                                              "columns": [{"column": "a", "dataref": "sim/x"}]})",
                               "c"),
        "\"k\" appears twice"));
}
