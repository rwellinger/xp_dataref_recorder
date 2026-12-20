/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "config/config_library.hpp"
#include <catch_amalgamated.hpp>
#include <fstream>

namespace
{
void write(const std::filesystem::path &path, const std::string &text)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path) << text;
}
} // namespace

TEST_CASE("the pilot's config replaces a shipped one of the same name", "[library]")
{
    const std::filesystem::path root = std::filesystem::temp_directory_path() / "xp_dataref_recorder_library_test";
    std::filesystem::remove_all(root);
    const char *column = R"({"columns": [{"column": "a", "dataref": "sim/x"}]})";
    write(root / "shipped" / "basic.json", column);
    write(root / "shipped" / "other.json", column);
    write(root / "shipped" / "readme.txt", "not a config");
    write(root / "user" / "basic.json", R"({"description": "mine", "columns": [{"column": "a", "dataref": "sim/x"}]})");
    write(root / "user" / "broken.json", "{");

    ConfigLibrary library;
    library.load(root / "shipped", root / "user");
    REQUIRE(library.entries().size() == 3);
    CHECK(library.entries()[0].name == "basic");
    CHECK(library.entries()[1].name == "broken");
    CHECK(library.entries()[2].name == "other");

    const ConfigEntry *basic = library.find("basic");
    REQUIRE(basic);
    CHECK_FALSE(basic->shipped);
    CHECK(basic->parsed.config.description == "mine");
    CHECK_FALSE(library.find("broken")->parsed.ok());
    CHECK(library.find("other")->shipped);
    CHECK(library.find("missing") == nullptr);

    library.load(root / "nowhere", root / "nothing");
    CHECK(library.entries().empty());
    std::filesystem::remove_all(root);
}
