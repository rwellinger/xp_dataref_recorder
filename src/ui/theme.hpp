/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include <imgui.h>

// One palette for every window. The colours carry meaning and keep it across windows:
// green = flown for you, amber = doing the job only partly, red = act now, cyan = a mode.
// Everything else is grey, so a coloured word is never decoration.
namespace Theme
{
constexpr ImVec4 rgb(int red, int green, int blue, int alpha = 255)
{
    return {static_cast<float>(red) / 255.f, static_cast<float>(green) / 255.f, static_cast<float>(blue) / 255.f,
            static_cast<float>(alpha) / 255.f};
}

// Surfaces, darkest first.
constexpr ImVec4 kSurface       = rgb(28, 31, 36);
constexpr ImVec4 kControl       = rgb(44, 49, 57);
constexpr ImVec4 kControlHover  = rgb(58, 64, 74);
constexpr ImVec4 kControlActive = rgb(72, 79, 91);
constexpr ImVec4 kBorder        = rgb(70, 74, 82);
constexpr ImVec4 kBorderHover   = rgb(110, 116, 126);
constexpr ImVec4 kBorderDead    = rgb(56, 60, 68);

// Text, brightest first.
constexpr ImVec4 kTextStrong = rgb(235, 240, 248);
constexpr ImVec4 kText       = rgb(215, 222, 232);
constexpr ImVec4 kTextLabel  = rgb(170, 176, 186);
constexpr ImVec4 kTextMuted  = rgb(120, 126, 136);
constexpr ImVec4 kTextDead   = rgb(85, 90, 98);
constexpr ImVec4 kTextOnLamp = rgb(20, 22, 26);
constexpr ImVec4 kLink       = rgb(115, 179, 255);

// Meanings.
constexpr ImVec4 kGreen      = rgb(90, 200, 110);
constexpr ImVec4 kAmber      = rgb(230, 180, 60);
constexpr ImVec4 kAmberHover = rgb(250, 205, 90);
constexpr ImVec4 kRed        = rgb(230, 88, 78);
constexpr ImVec4 kCyan       = rgb(80, 200, 230);
constexpr ImVec4 kBand       = rgb(60, 110, 70);
constexpr ImVec4 kMarker     = rgb(150, 156, 168);

// Corner radius of everything drawn by hand, the same as the style's frames.
constexpr float kRounding = 3.f;

inline ImU32 u32(const ImVec4 &colour) { return ImGui::ColorConvertFloat4ToU32(colour); }

// Sets the style of the current context: the palette instead of ImGui's blue.
void apply(ImGuiStyle &style);
} // namespace Theme
