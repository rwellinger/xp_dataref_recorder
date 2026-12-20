/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "util/preferences_text.hpp"

#include <sstream>

namespace
{
std::string trimmed(const std::string &value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}
} // namespace

std::string PreferencesText::value_of(const std::string &text, const std::string &key)
{
    if (key.empty())
        return {};

    std::istringstream stream(text);
    std::string        line;
    while (std::getline(stream, line))
    {
        if (line.compare(0, key.size(), key) != 0)
            continue;
        if (line.size() <= key.size() || line[key.size()] != ' ')
            continue;
        return trimmed(line.substr(key.size() + 1));
    }
    return {};
}
