/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "recording/csv_format.hpp"
#include <catch_amalgamated.hpp>
#include <clocale>
#include <cmath>
#include <limits>

TEST_CASE("an empty field is not a zero", "[csv]")
{
    CHECK(CsvFormat::field(SampledValue::none(), 5).empty());
    CHECK(CsvFormat::field(SampledValue::of_number(std::numeric_limits<double>::quiet_NaN(), false), 5).empty());
    CHECK(CsvFormat::field(SampledValue::of_number(std::numeric_limits<double>::infinity(), false), 5).empty());
    CHECK(CsvFormat::field(SampledValue::of_number(0.0, false), 2) == "0.00");
}

TEST_CASE("numbers: fixed decimals, ints whole, text escaped", "[csv]")
{
    CHECK(CsvFormat::field(SampledValue::of_number(1.23456789, false), 5) == "1.23457");
    CHECK(CsvFormat::field(SampledValue::of_number(-0.5, false), 0) == "-0");
    CHECK(CsvFormat::field(SampledValue::of_number(3.0, true), 5) == "3");
    CHECK(CsvFormat::field(SampledValue::of_text("EC35"), 5) == "EC35");
    CHECK(CsvFormat::field(SampledValue::of_text("a,b"), 5) == "\"a,b\"");
    CHECK(CsvFormat::escape("say \"hi\", then") == "\"say \"\"hi\"\", then\"");
}

TEST_CASE("the decimal point survives a German locale", "[csv]")
{
    const char       *previous = std::setlocale(LC_NUMERIC, nullptr);
    const std::string saved    = previous ? previous : "C";
    std::setlocale(LC_NUMERIC, "de_DE.UTF-8");
    CHECK(CsvFormat::number(0.5, 2) == "0.50");
    std::setlocale(LC_NUMERIC, saved.c_str());
}

TEST_CASE("a line, a metadata line, a client's block", "[csv]")
{
    CHECK(CsvFormat::line({"1", "", "x"}) == "1,,x\n");
    CHECK(CsvFormat::metadata_line("rig", "sim\nrig") == "# rig = sim rig\n");
    CHECK(CsvFormat::metadata_block("plugin = x\n\n# already\r\nversion = 1") ==
          "# plugin = x\n# already\n# version = 1\n");
}
