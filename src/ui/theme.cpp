/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "ui/theme.hpp"

void Theme::apply(ImGuiStyle &style)
{
    ImGui::StyleColorsDark(&style);

    style.WindowPadding    = ImVec2(10.f, 10.f);
    style.FramePadding     = ImVec2(8.f, 4.f);
    style.ItemSpacing      = ImVec2(8.f, 6.f);
    style.ItemInnerSpacing = ImVec2(6.f, 4.f);
    style.FrameRounding    = kRounding;
    style.GrabRounding     = kRounding;
    style.PopupRounding    = kRounding;
    style.TabRounding      = kRounding;
    style.ChildRounding    = kRounding;
    style.ScrollbarSize    = 12.f;
    style.GrabMinSize      = 10.f;
    style.FrameBorderSize  = 1.f;
    style.PopupBorderSize  = 1.f;

    // The interactive accent is a light grey, not a colour: every colour here already
    // means something, and a blue slider next to a cyan TAXI lamp would read as a mode.
    const ImVec4 accent = kTextLabel;

    ImVec4 *colours                             = style.Colors;
    colours[ImGuiCol_Text]                      = kText;
    colours[ImGuiCol_TextDisabled]              = kTextMuted;
    colours[ImGuiCol_PopupBg]                   = rgb(24, 26, 30, 245);
    colours[ImGuiCol_ChildBg]                   = rgb(0, 0, 0, 0);
    colours[ImGuiCol_Border]                    = kBorder;
    colours[ImGuiCol_BorderShadow]              = rgb(0, 0, 0, 0);
    colours[ImGuiCol_FrameBg]                   = kSurface;
    colours[ImGuiCol_FrameBgHovered]            = kControl;
    colours[ImGuiCol_FrameBgActive]             = kControlHover;
    colours[ImGuiCol_CheckMark]                 = accent;
    colours[ImGuiCol_SliderGrab]                = kMarker;
    colours[ImGuiCol_SliderGrabActive]          = accent;
    colours[ImGuiCol_Button]                    = kControl;
    colours[ImGuiCol_ButtonHovered]             = kControlHover;
    colours[ImGuiCol_ButtonActive]              = kControlActive;
    colours[ImGuiCol_Header]                    = kControl;
    colours[ImGuiCol_HeaderHovered]             = kControlHover;
    colours[ImGuiCol_HeaderActive]              = kControlActive;
    colours[ImGuiCol_Separator]                 = kBorder;
    colours[ImGuiCol_SeparatorHovered]          = kBorderHover;
    colours[ImGuiCol_SeparatorActive]           = accent;
    colours[ImGuiCol_ResizeGrip]                = rgb(0, 0, 0, 0);
    colours[ImGuiCol_ResizeGripHovered]         = kBorderHover;
    colours[ImGuiCol_ResizeGripActive]          = accent;
    colours[ImGuiCol_Tab]                       = kSurface;
    colours[ImGuiCol_TabHovered]                = kControlHover;
    colours[ImGuiCol_TabSelected]               = kControl;
    colours[ImGuiCol_TabSelectedOverline]       = accent;
    colours[ImGuiCol_TabDimmed]                 = kSurface;
    colours[ImGuiCol_TabDimmedSelected]         = kControl;
    colours[ImGuiCol_TabDimmedSelectedOverline] = kBorder;
    colours[ImGuiCol_ScrollbarBg]               = rgb(0, 0, 0, 0);
    colours[ImGuiCol_ScrollbarGrab]             = kControl;
    colours[ImGuiCol_ScrollbarGrabHovered]      = kControlHover;
    colours[ImGuiCol_ScrollbarGrabActive]       = kControlActive;
    colours[ImGuiCol_PlotHistogram]             = kMarker;
    colours[ImGuiCol_PlotHistogramHovered]      = accent;
    colours[ImGuiCol_TableHeaderBg]             = kControl;
    colours[ImGuiCol_TableBorderStrong]         = kBorder;
    colours[ImGuiCol_TableBorderLight]          = kBorderDead;
    colours[ImGuiCol_TableRowBg]                = rgb(0, 0, 0, 0);
    colours[ImGuiCol_TableRowBgAlt]             = rgb(255, 255, 255, 8);
    colours[ImGuiCol_TextSelectedBg]            = rgb(110, 116, 126, 110);
    colours[ImGuiCol_NavCursor]                 = accent;
}
