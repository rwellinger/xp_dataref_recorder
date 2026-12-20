/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

// What one recording reads, as data: a JSON file the plugin loads, usually written by
// hand or by Claude Code for the question at hand. SDK-free, so the parser is tested
// without a sim.
//
// The parser is strict. A key it does not know is an error, not a silent default: a typo
// in "precison" would otherwise record five decimals while the author believed in two, and
// nothing in the log would say so.

// How a dataref is read. Auto takes the most precise type the dataref offers.
enum class ValueType : std::uint8_t
{
    Auto,
    Int,
    Float,
    Double,
    Bytes,
};

const char *value_type_word(ValueType type);

// One dataref, read into one column (or one metadata line).
struct DatarefSpec
{
    std::string name; // the column name, or the metadata key
    std::string dataref;
    int         index     = -1; // element of an array dataref; -1 = scalar
    int         precision = 5;  // decimals of a float or double; ints are written whole
    ValueType   type      = ValueType::Auto;
};

// The optional label column: a word the pilot steps through on a button, written into every
// row, so a flight can be cut into the stretches that were meant to be measured.
struct LabelSpec
{
    std::string              column = "label";
    std::vector<std::string> values;

    bool enabled() const { return !values.empty(); }
};

struct RecordingConfig
{
    std::string name; // the file's stem unless the JSON names it
    std::string description;
    std::string file_prefix;   // output file name prefix; the name unless given
    double      rate_hz = 0.0; // 0 = every frame

    std::vector<DatarefSpec> metadata; // read once, when recording starts
    std::vector<DatarefSpec> columns;  // read every row
    LabelSpec                labels;
};

// Columns the recorder writes itself, ahead of the configured ones, always in this order:
// seconds, delta_seconds, paused, event, then the label column if labels are configured.
inline constexpr const char *kBuiltInColumns[] = {"seconds", "delta_seconds", "paused", "event"};

struct ConfigParseResult
{
    RecordingConfig          config;
    std::vector<std::string> errors;

    bool ok() const { return errors.empty(); }
};

// fallback_name: the name when the JSON carries none, normally the file's stem.
ConfigParseResult parse_recording_config(const std::string &json_text, const std::string &fallback_name);

// Every column name of a row, built-ins first, in the order they are written.
std::vector<std::string> all_column_names(const RecordingConfig &config);
