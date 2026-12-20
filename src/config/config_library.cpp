/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "config/config_library.hpp"

#include "util/utf8_path.hpp"
#include <algorithm>
#include <fstream>
#include <iterator>

namespace
{
std::string read_file(const std::filesystem::path &path)
{
    std::ifstream file(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

void read_directory(const std::filesystem::path &directory, bool shipped, std::vector<ConfigEntry> &entries)
{
    std::error_code error;
    if (!std::filesystem::is_directory(directory, error))
        return;
    for (const auto &item : std::filesystem::directory_iterator(directory, error))
    {
        if (!item.is_regular_file(error) || item.path().extension() != ".json")
            continue;
        ConfigEntry entry;
        entry.name    = utf8_string(item.path().stem());
        entry.path    = item.path();
        entry.shipped = shipped;
        entry.parsed  = parse_recording_config(read_file(item.path()), entry.name);

        auto same_name = std::find_if(entries.begin(), entries.end(),
                                      [&](const ConfigEntry &existing) { return existing.name == entry.name; });
        if (same_name != entries.end())
            *same_name = std::move(entry);
        else
            entries.push_back(std::move(entry));
    }
}
} // namespace

void ConfigLibrary::load(const std::filesystem::path &shipped_directory, const std::filesystem::path &user_directory)
{
    m_entries.clear();
    // Shipped first, so a pilot's file of the same name replaces it.
    read_directory(shipped_directory, true, m_entries);
    read_directory(user_directory, false, m_entries);
    std::sort(m_entries.begin(), m_entries.end(),
              [](const ConfigEntry &left, const ConfigEntry &right) { return left.name < right.name; });
}

const ConfigEntry *ConfigLibrary::find(const std::string &name) const
{
    for (const ConfigEntry &entry : m_entries)
    {
        if (entry.name == name)
            return &entry;
    }
    return nullptr;
}
