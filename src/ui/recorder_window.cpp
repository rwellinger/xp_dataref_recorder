/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "ui/recorder_window.hpp"

#include "recording/recorder.hpp"
#include "settings/recorder_settings.hpp"
#include "ui/about_window.hpp"
#include "ui/plugin_window.hpp"
#include "ui/theme.hpp"
#include "util/utf8_path.hpp"
#include <algorithm>
#include <cstdio>
#include <imgui.h>

namespace
{
constexpr int   kWidth     = 460;
constexpr int   kHeight    = 420;
constexpr float kScaleStep = 0.1f;
constexpr float kMinScale  = 0.5f;
constexpr float kMaxScale  = 2.0f;

PluginWindow s_window;

std::size_t unresolved_count(const std::vector<BoundDataref> &bound)
{
    return static_cast<std::size_t>(
        std::count_if(bound.begin(), bound.end(), [](const BoundDataref &item) { return !item.resolved(); }));
}

std::string entry_label(const ConfigEntry &entry)
{
    std::string label = entry.name;
    if (entry.shipped)
        label += "  (shipped)";
    if (!entry.parsed.ok())
        label += "  (errors)";
    return label;
}

void draw_config_choice()
{
    const ConfigEntry *chosen  = Recorder::chosen_config();
    const std::string  preview = chosen ? entry_label(*chosen) : std::string("- choose a config -");

    ImGui::BeginDisabled(Recorder::is_recording());
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 80.f);
    if (ImGui::BeginCombo("##config", preview.c_str()))
    {
        for (const ConfigEntry &entry : Recorder::library().entries())
        {
            const bool selected = chosen && chosen->name == entry.name;
            if (ImGui::Selectable(entry_label(entry).c_str(), selected))
                Recorder::choose_config(entry.name);
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    if (ImGui::Button("Reload"))
        Recorder::reload_configs();
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("Reads every config again from the plugin's configs/ folder and from\n"
                          "Output/preferences/xp_dataref_recorder/.");

    if (Recorder::library().entries().empty())
        ImGui::TextColored(Theme::kAmber, "No config found. Put a .json into Output/preferences/xp_dataref_recorder/.");
    if (!chosen)
        return;

    ImGui::TextDisabled("%s", utf8_string(chosen->path).c_str());
    if (!chosen->parsed.config.description.empty())
        ImGui::TextWrapped("%s", chosen->parsed.config.description.c_str());
    for (const std::string &error : chosen->parsed.errors)
        ImGui::TextColored(Theme::kRed, "%s", error.c_str());
}

void draw_unresolved(const char *title, const std::vector<BoundDataref> &bound)
{
    const std::size_t missing = unresolved_count(bound);
    if (bound.empty())
        return;
    if (missing == 0)
    {
        ImGui::TextColored(Theme::kGreen, "%s: all %zu found", title, bound.size());
        return;
    }
    ImGui::TextColored(Theme::kAmber, "%s: %zu of %zu not readable (written empty)", title, missing, bound.size());
    for (const BoundDataref &item : bound)
    {
        if (item.resolved())
            continue;
        ImGui::BulletText("%s  %s  - %s", item.spec().name.c_str(), item.spec().dataref.c_str(),
                          item.problem().c_str());
    }
}

void draw_recording()
{
    const bool recording = Recorder::is_recording();
    if (recording)
        ImGui::PushStyleColor(ImGuiCol_Button, Theme::kRed);
    if (ImGui::Button(recording ? "Stop recording" : "Start recording", ImVec2(160.f, 0.f)))
        Recorder::toggle();
    if (recording)
        ImGui::PopStyleColor();

    if (recording)
    {
        ImGui::SameLine();
        if (ImGui::Button("Marker"))
            Recorder::add_marker();
        const int seconds = static_cast<int>(Recorder::elapsed_seconds());
        ImGui::TextColored(Theme::kRed, "REC %02d:%02d", seconds / 60, seconds % 60);
        ImGui::SameLine();
        ImGui::TextDisabled("%s  (%zu rows, %zu markers)", Recorder::file_name().c_str(), Recorder::row_count(),
                            Recorder::marker_count());
    }
    if (!Recorder::last_problem().empty())
        ImGui::TextColored(Theme::kRed, "%s", Recorder::last_problem().c_str());
}

void draw_labels()
{
    if (!Recorder::has_labels())
        return;
    ImGui::SetNextItemWidth(200.f);
    if (ImGui::BeginCombo("Label", Recorder::label().c_str()))
    {
        for (const std::string &value : Recorder::label_values())
        {
            if (ImGui::Selectable(value.c_str(), value == Recorder::label()))
                Recorder::set_label(value);
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    if (ImGui::Button("New attempt"))
        Recorder::restart_label();
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Same label, new segment: the event cuts the log where the next try begins.");
}

// In steps, never a slider: a control that scales its own window wanders away under the mouse.
void draw_options()
{
    RecorderSettings &settings = RecorderSettingsStore::current();
    ImGui::Checkbox("Messages over the sim", &settings.screen_messages);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Started, stopped, marker, label: for a few seconds over the sim.");
    ImGui::Checkbox("REC over the sim", &settings.rec_badge);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("\"REC 01:23 label\" over the sim for as long as a recording runs.");
    ImGui::Spacing();

    ImGui::TextUnformatted("Text size");
    ImGui::SameLine();
    float scale = settings.ui_scale;
    if (ImGui::SmallButton(" - "))
        scale -= kScaleStep;
    ImGui::SameLine();
    if (ImGui::SmallButton(" + "))
        scale += kScaleStep;
    scale = std::clamp(scale, kMinScale, kMaxScale);
    if (scale != settings.ui_scale)
    {
        settings.ui_scale = scale;
        s_window.set_ui_scale(scale);
        AboutWindow::set_ui_scale(scale);
    }
}

void draw_main()
{
    draw_config_choice();
    ImGui::Separator();
    draw_unresolved("Columns", Recorder::columns());
    draw_unresolved("Metadata", Recorder::metadata());
    ImGui::Separator();
    draw_recording();
    draw_labels();
}

void draw_contents()
{
    if (!ImGui::BeginTabBar("##recorder_tabs"))
        return;
    if (ImGui::BeginTabItem("Main"))
    {
        draw_main();
        ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Settings"))
    {
        draw_options();
        ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
}
} // namespace

void RecorderWindow::init()
{
    const RecorderSettings &settings = RecorderSettingsStore::current();
    s_window.create("Dataref Recorder", "##dataref_recorder", kWidth, kHeight, settings.window, settings.ui_scale,
                    draw_contents);
    if (settings.window.valid && settings.window.visible)
        s_window.set_visible(true);
}

void RecorderWindow::stop()
{
    RecorderSettingsStore::current().window = s_window.geometry();
    s_window.destroy();
}

void RecorderWindow::toggle() { s_window.toggle(); }

void RecorderWindow::sync_visibility() { s_window.sync_visibility(); }
