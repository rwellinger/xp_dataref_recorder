/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "settings/recorder_settings.hpp"

#include <algorithm>
#include <locale>
#include <sstream>

namespace
{
constexpr float kMinScale = 0.5f;
constexpr float kMaxScale = 2.0f;

std::string trimmed(const std::string &value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

bool read_int(const std::string &text, int &target)
{
    std::istringstream in(text);
    in.imbue(std::locale::classic());
    int value = 0;
    if (!(in >> value))
        return false;
    target = value;
    return true;
}

bool read_float(const std::string &text, float &target)
{
    std::istringstream in(text);
    in.imbue(std::locale::classic());
    float value = 0.f;
    if (!(in >> value))
        return false;
    target = value;
    return true;
}

bool read_bool(const std::string &text, bool &target)
{
    if (text != "0" && text != "1")
        return false;
    target = text == "1";
    return true;
}

void apply(RecorderSettings &settings, const std::string &key, const std::string &value)
{
    WindowGeometry &window = settings.window;
    if (key == "config")
        settings.config = value;
    else if (key == "label")
        settings.label = value;
    else if (key == "ui_scale" && read_float(value, settings.ui_scale))
        settings.ui_scale = std::clamp(settings.ui_scale, kMinScale, kMaxScale);
    else if (key == "screen_messages")
        read_bool(value, settings.screen_messages);
    else if (key == "rec_badge")
        read_bool(value, settings.rec_badge);
    else if (key == "window_left")
        window.valid = read_int(value, window.left);
    else if (key == "window_top")
        read_int(value, window.top);
    else if (key == "window_right")
        read_int(value, window.right);
    else if (key == "window_bottom")
        read_int(value, window.bottom);
    else if (key == "window_visible")
        read_bool(value, window.visible);
}
} // namespace

RecorderSettings RecorderSettingsText::parse(const std::string &text)
{
    RecorderSettings   settings;
    std::istringstream lines(text);
    std::string        line;
    while (std::getline(lines, line))
    {
        const std::string content = trimmed(line);
        if (content.empty() || content[0] == '#')
            continue;
        const auto equals = content.find('=');
        if (equals == std::string::npos)
            continue;
        apply(settings, trimmed(content.substr(0, equals)), trimmed(content.substr(equals + 1)));
    }
    return settings;
}

std::string RecorderSettingsText::serialize(const RecorderSettings &settings)
{
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << "# xp_dataref_recorder - written by the plugin\n";
    out << "config = " << settings.config << "\n";
    out << "label = " << settings.label << "\n";
    out << "ui_scale = " << settings.ui_scale << "\n";
    out << "screen_messages = " << (settings.screen_messages ? 1 : 0) << "\n";
    out << "rec_badge = " << (settings.rec_badge ? 1 : 0) << "\n";
    if (settings.window.valid)
    {
        out << "window_left = " << settings.window.left << "\n";
        out << "window_top = " << settings.window.top << "\n";
        out << "window_right = " << settings.window.right << "\n";
        out << "window_bottom = " << settings.window.bottom << "\n";
        out << "window_visible = " << (settings.window.visible ? 1 : 0) << "\n";
    }
    return out.str();
}
