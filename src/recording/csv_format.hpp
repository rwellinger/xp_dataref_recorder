/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include <string>
#include <vector>

// One value as read from the sim. Not valid when the dataref is missing, out of range or
// NaN: such a field is written empty, never as 0, which would read as a measured zero.
struct SampledValue
{
    bool        valid    = false;
    bool        integral = false; // an int dataref: written whole, whatever the precision
    bool        is_text  = false; // a bytes dataref
    double      number   = 0.0;
    std::string text;

    static SampledValue none() { return {}; }
    static SampledValue of_number(double value, bool integral);
    static SampledValue of_text(std::string value);
};

// The CSV the recorder writes, without files or the SDK. Numbers in the classic locale
// whatever the sim set the process to: under a German locale "0,5" would shift every
// following column by one.
namespace CsvFormat
{
// Quoted only when it has to be.
std::string escape(const std::string &text);

// Fixed-point with `precision` decimals; empty when not finite.
std::string number(double value, int precision);

std::string field(const SampledValue &value, int precision);

// Fields joined by commas, newline included. The fields are already formatted.
std::string line(const std::vector<std::string> &fields);

// "# key = value", newline included. Line breaks in the value become spaces, so one value
// cannot open a second line the analysis would read as a key of its own.
std::string metadata_line(const std::string &key, const std::string &value);

// Lines a client sent: each prefixed "# " unless it already starts with '#'; empty ones
// dropped. A half-commented block would break the reader exactly where it matters.
std::string metadata_block(const std::string &text);
} // namespace CsvFormat
