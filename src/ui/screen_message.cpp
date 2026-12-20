/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "ui/screen_message.hpp"

#include "ui/theme.hpp"
#include <XPLM/XPLMDisplay.h>
#include <XPLM/XPLMGraphics.h>
#include <XPLM/XPLMProcessing.h>
#include <imgui.h>
#include <string>

namespace
{
constexpr const char *kPrefix = "Recorder: ";

struct Line
{
    std::string text;
    float       colour[4] = {1.f, 1.f, 1.f, 1.f};
};

Line  s_message;
float s_message_until = 0.f;
Line  s_warning;
// Whether warn() was called since the last refresh(): a warning lasts as long as it is said.
bool s_warning_said = false;
bool s_registered   = false;

void set_colour(Line &line, const ImVec4 &colour)
{
    line.colour[0] = colour.x;
    line.colour[1] = colour.y;
    line.colour[2] = colour.z;
}

bool message_due() { return !s_message.text.empty() && XPLMGetElapsedTime() <= s_message_until; }

bool anything_on_screen() { return message_due() || !s_warning.text.empty(); }

// Centred, at a share of the screen's height from the bottom, on X-Plane's own dark box: light
// text alone was lost against a taxiway's concrete (Rob, 2026-10-31).
void draw_line(const Line &line, float height_share)
{
    int width  = 0;
    int height = 0;
    XPLMGetScreenSize(&width, &height);
    int char_height = 0;
    XPLMGetFontDimensions(xplmFont_Proportional, nullptr, &char_height, nullptr);
    const float text_width =
        XPLMMeasureString(xplmFont_Proportional, line.text.c_str(), static_cast<int>(line.text.size()));
    const int x       = width / 2 - static_cast<int>(text_width / 2.f);
    const int y       = static_cast<int>(static_cast<float>(height) * height_share);
    const int padding = char_height / 2 + 2;
    XPLMDrawTranslucentDarkBox(x - padding, y + char_height + padding, x + static_cast<int>(text_width) + padding,
                               y - padding);
    float colour[4] = {line.colour[0], line.colour[1], line.colour[2], line.colour[3]};
    XPLMDrawString(colour, x, y, const_cast<char *>(line.text.c_str()), nullptr, xplmFont_Proportional);
}

int draw(XPLMDrawingPhase, int, void *)
{
    XPLMSetGraphicsState(0, 0, 0, 1, 1, 0, 0);
    if (!s_warning.text.empty())
        draw_line(s_warning, 0.16f);
    if (message_due())
        draw_line(s_message, 0.12f);
    return 1;
}

void register_as_needed()
{
    const bool wanted = anything_on_screen();
    if (wanted == s_registered)
        return;
    if (wanted)
        XPLMRegisterDrawCallback(draw, xplm_Phase_Window, 1, nullptr);
    else
        XPLMUnregisterDrawCallback(draw, xplm_Phase_Window, 1, nullptr);
    s_registered = wanted;
}
} // namespace

void ScreenMessage::show(const char *text, float seconds)
{
    s_message.text = std::string(kPrefix) + text;
    // Information, not a caution: cyan, as the palette has it for a mode.
    set_colour(s_message, Theme::kCyan);
    s_message_until = XPLMGetElapsedTime() + seconds;
    // At once, so the first frame is not missed while the sim's flight loops stand still.
    register_as_needed();
}

void ScreenMessage::warn(const char *text, const ImVec4 &colour)
{
    s_warning.text = std::string(kPrefix) + text;
    set_colour(s_warning, colour);
    s_warning_said = true;
    register_as_needed();
}

void ScreenMessage::refresh()
{
    if (!s_warning_said)
        s_warning.text.clear();
    s_warning_said = false;
    if (!message_due())
        s_message.text.clear();
    register_as_needed();
}

void ScreenMessage::stop()
{
    if (s_registered)
        XPLMUnregisterDrawCallback(draw, xplm_Phase_Window, 1, nullptr);
    s_registered = false;
    s_message.text.clear();
    s_warning.text.clear();
}
