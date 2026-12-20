/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "recording/csv_format.hpp"

#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

SampledValue SampledValue::of_number(double value, bool integral)
{
    SampledValue sampled;
    sampled.valid    = std::isfinite(value);
    sampled.integral = integral;
    sampled.number   = value;
    return sampled;
}

SampledValue SampledValue::of_text(std::string value)
{
    SampledValue sampled;
    sampled.valid   = true;
    sampled.is_text = true;
    sampled.text    = std::move(value);
    return sampled;
}

std::string CsvFormat::escape(const std::string &text)
{
    if (text.find_first_of(",\"\n\r") == std::string::npos)
        return text;

    std::string quoted = "\"";
    for (char character : text)
    {
        if (character == '"')
            quoted += '"';
        quoted += character;
    }
    quoted += '"';
    return quoted;
}

std::string CsvFormat::number(double value, int precision)
{
    if (!std::isfinite(value))
        return {};
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

std::string CsvFormat::field(const SampledValue &value, int precision)
{
    if (!value.valid)
        return {};
    if (value.is_text)
        return escape(value.text);
    return number(value.number, value.integral ? 0 : precision);
}

std::string CsvFormat::line(const std::vector<std::string> &fields)
{
    std::string out;
    for (std::size_t i = 0; i < fields.size(); ++i)
    {
        if (i > 0)
            out += ',';
        out += fields[i];
    }
    out += '\n';
    return out;
}

std::string CsvFormat::metadata_line(const std::string &key, const std::string &value)
{
    std::string flat = value;
    for (char &character : flat)
    {
        if (character == '\n' || character == '\r')
            character = ' ';
    }
    return "# " + key + " = " + flat + "\n";
}

std::string CsvFormat::metadata_block(const std::string &text)
{
    std::istringstream lines(text);
    std::string        line;
    std::string        out;
    while (std::getline(lines, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;
        out += (line[0] == '#' ? "" : "# ") + line + "\n";
    }
    return out;
}
