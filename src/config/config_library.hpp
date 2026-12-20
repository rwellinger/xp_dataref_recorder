/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include "config/recording_config.hpp"
#include <filesystem>
#include <string>
#include <vector>

// The configs there are to choose from: the ones shipped in the plugin's own folder, and the
// pilot's in X-Plane's preferences folder. A pilot's file of the same name as a shipped one
// takes its place, so a shipped config can be adapted without being edited in a tree an
// update overwrites. SDK-free: the two folders are handed in.
struct ConfigEntry
{
    std::string           name; // file stem; what the window lists and the settings remember
    std::filesystem::path path;
    bool                  shipped = false;
    ConfigParseResult     parsed;
};

class ConfigLibrary
{
  public:
    // Reads every *.json in both folders. A folder that does not exist is simply empty.
    void load(const std::filesystem::path &shipped_directory, const std::filesystem::path &user_directory);

    const std::vector<ConfigEntry> &entries() const { return m_entries; }

    // nullptr when there is none of that name.
    const ConfigEntry *find(const std::string &name) const;

  private:
    std::vector<ConfigEntry> m_entries;
};
