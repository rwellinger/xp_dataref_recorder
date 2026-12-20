/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

#include "config/config_library.hpp"
#include "sim/dataref_reader.hpp"
#include <cstddef>
#include <string>
#include <vector>

// Records the datarefs of the chosen config to CSV, one row per frame (or at the config's
// rate), so a flight can be flown once and analysed offline as often as needed.
//
// Sampled before the flight model, i.e. after every plugin finished the frame before: a
// client that writes its state after the flight model (the heli assistant does) and the sim's
// own datarefs then come from the same frame, whichever order X-Plane runs the plugins in.
namespace Recorder
{
void init();
void shutdown();

// Configs: reads both folders again, and the chosen one with them. A config with errors
// stays listed, with its errors, and cannot be recorded with.
void                 reload_configs();
const ConfigLibrary &library();
bool                 choose_config(const std::string &name);
const ConfigEntry   *chosen_config();
// The chosen config's datarefs, bound: what resolved, what did not and why.
const std::vector<BoundDataref> &columns();
const std::vector<BoundDataref> &metadata();

// Datarefs registered by an aircraft are gone with it; look them up again.
void aircraft_loaded();

// False when it could not start: no usable config, or the file did not open. The reason is in
// last_problem().
bool               start();
void               stop();
void               toggle();
bool               is_recording();
const std::string &last_problem();

void add_marker();
void note_event(const std::string &event);
// Metadata from a client, during the start broadcast only.
void add_metadata(const std::string &text);

// The label column, when the config has one.
bool                            has_labels();
const std::vector<std::string> &label_values();
const std::string              &label();
void                            set_label(const std::string &label);
void                            step_label(int direction);
// A new attempt at the same label: the event marks the boundary the analysis cuts at.
void restart_label();

// Once per frame, before the flight model.
void update(float delta_seconds);

// For the window and the badge.
double      elapsed_seconds();
std::size_t row_count();
std::size_t marker_count();
std::string file_name();
} // namespace Recorder
