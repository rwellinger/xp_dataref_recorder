/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "recording/recorder.hpp"

#include "link/recorder_protocol.hpp"
#include "recording/csv_format.hpp"
#include "recording/event_buffer.hpp"
#include "recording/label_cycle.hpp"
#include "recording/sample_clock.hpp"
#include "settings/recorder_settings.hpp"
#include "sim/sim_preferences.hpp"
#include "sim/xplane_paths.hpp"
#include "util/platform.hpp"
#include <XPLM/XPLMDataAccess.h>
#include <XPLM/XPLMPlanes.h>
#include <XPLM/XPLMPlugin.h>
#include <XPLM/XPLMUtilities.h>
#include <cctype>
#include <ctime>
#include <fstream>

namespace
{
// Losing the tail of a log costs the most interesting seconds: a run usually ends because
// something went wrong. Flushing every row is too expensive at frame rate, so at most one
// second is ever at risk.
constexpr double kFlushIntervalSeconds = 1.0;
// An add-on registers its datarefs when it pleases; the missing ones are looked for again.
constexpr double kResolveRetrySeconds = 1.0;

ConfigLibrary             s_library;
std::string               s_chosen;
std::vector<BoundDataref> s_columns;
std::vector<BoundDataref> s_metadata;
LabelCycle                s_labels;

std::ofstream s_file;
std::string   s_file_name;
std::string   s_problem;
bool          s_recording           = false;
bool          s_collecting_metadata = false;
std::string   s_client_metadata;
EventBuffer   s_events;
SampleClock   s_clock;
double        s_elapsed      = 0.0;
double        s_since_row    = 0.0;
double        s_since_flush  = 0.0;
double        s_since_lookup = 0.0;
std::size_t   s_rows         = 0;
std::size_t   s_markers      = 0;

XPLMDataRef s_paused            = nullptr;
XPLMDataRef s_recording_dataref = nullptr;

void log(const std::string &text) { XPLMDebugString(("[xp_dataref_recorder] " + text + "\n").c_str()); }

std::string timestamp()
{
    const std::time_t now = std::time(nullptr);
    std::tm           local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[32] = {};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d_%H-%M-%S", &local);
    return buffer;
}

int GetRecording(void *) { return s_recording ? 1 : 0; }

std::vector<BoundDataref> bind(const std::vector<DatarefSpec> &specs)
{
    std::vector<BoundDataref> bound;
    bound.reserve(specs.size());
    for (const DatarefSpec &spec : specs)
        bound.emplace_back(spec);
    for (BoundDataref &item : bound)
        item.resolve();
    return bound;
}

void resolve_missing(std::vector<BoundDataref> &bound)
{
    for (BoundDataref &item : bound)
    {
        if (!item.resolved())
            item.resolve();
    }
}

void resolve_all(std::vector<BoundDataref> &bound)
{
    for (BoundDataref &item : bound)
        item.resolve();
}

// The chosen config, applied: bound and with its labels. Unusable configs bind nothing.
void apply_chosen()
{
    s_columns.clear();
    s_metadata.clear();
    s_labels.set_values({});
    const ConfigEntry *entry = s_library.find(s_chosen);
    if (!entry || !entry->parsed.ok())
        return;
    s_columns  = bind(entry->parsed.config.columns);
    s_metadata = bind(entry->parsed.config.metadata);
    s_labels.set_values(entry->parsed.config.labels.values);
    // Pick the label back up where the last session left it.
    s_labels.select(RecorderSettingsStore::current().label);
}

std::string aircraft_file()
{
    char file[512]  = {};
    char path[1024] = {};
    XPLMGetNthAircraftModel(0, file, path);
    return file;
}

// What every log carries, whoever asked for it: which sim, which aircraft, which machine.
// The values of a flight are measurements of one flight model, and 12.5 is announced as a
// flight model update: a log that does not say which sim flew it cannot later answer whether
// a value moved. Absent means unknown: a line is left out rather than filled with a guess.
std::string recorder_metadata(const ConfigEntry &entry)
{
    std::string out = "# xp_dataref_recorder log\n";
    out += CsvFormat::metadata_line("recorder", std::string("xp_dataref_recorder ") + XP_DATAREF_RECORDER_VERSION);
    out += CsvFormat::metadata_line("recorded", timestamp());
    out += CsvFormat::metadata_line("config", entry.name + (entry.shipped ? " (shipped)" : ""));
    if (entry.parsed.config.rate_hz > 0.0)
        out += CsvFormat::metadata_line("rate_hz", CsvFormat::number(entry.parsed.config.rate_hz, 2));

    int                   xplane_version = 0;
    int                   xplm_version   = 0;
    XPLMHostApplicationID host           = xplm_Host_Unknown;
    XPLMGetVersions(&xplane_version, &xplm_version, &host);
    if (xplane_version > 0)
        out += CsvFormat::metadata_line("xplane", std::to_string(xplane_version));
    // "Flight model per frame" has no dataref; it sets how often the flight model integrates
    // per frame, so it is half of every loop measured against the log.
    const std::string fm_per_frame = SimPreferences::flight_model_per_frame();
    if (!fm_per_frame.empty())
        out += CsvFormat::metadata_line("fm_per_frame", fm_per_frame);
    out += CsvFormat::metadata_line("os", platform_name());
    out += CsvFormat::metadata_line("acf_file", aircraft_file());

    for (const BoundDataref &item : s_metadata)
    {
        const SampledValue value = item.read();
        if (value.valid)
            out += CsvFormat::metadata_line(
                item.spec().name, value.is_text ? value.text : CsvFormat::field(value, item.spec().precision));
        else
            out += CsvFormat::metadata_line(item.spec().name + "_missing", item.spec().dataref);
    }
    return out;
}

// Asks every plugin for what it wants in the block, synchronously: the answers arrive before
// the broadcast returns.
std::string client_metadata()
{
    s_client_metadata.clear();
    s_collecting_metadata = true;
    XPLMSendMessageToPlugin(XPLM_NO_PLUGIN_ID, RecorderProtocol::kMessageRecordingStarted, nullptr);
    s_collecting_metadata = false;
    return s_client_metadata;
}

std::string header()
{
    const ConfigEntry *entry = s_library.find(s_chosen);
    return CsvFormat::line(all_column_names(entry->parsed.config));
}

void write_row(const std::string &event, double delta_seconds)
{
    std::vector<std::string> fields;
    fields.reserve(5 + s_columns.size());
    fields.push_back(CsvFormat::number(s_elapsed, 4));
    fields.push_back(CsvFormat::number(delta_seconds, 4));
    fields.emplace_back(s_paused && XPLMGetDatai(s_paused) != 0 ? "1" : "0");
    fields.push_back(CsvFormat::escape(event));
    if (s_labels.enabled())
        fields.push_back(CsvFormat::escape(s_labels.current()));
    for (const BoundDataref &column : s_columns)
        fields.push_back(CsvFormat::field(column.read(), column.spec().precision));
    s_file << CsvFormat::line(fields);
    ++s_rows;
}

void remember_label() { RecorderSettingsStore::current().label = s_labels.current(); }
} // namespace

void Recorder::init()
{
    s_paused            = XPLMFindDataRef("sim/time/paused");
    s_recording_dataref = XPLMRegisterDataAccessor(RecorderProtocol::kRecordingDataref, xplmType_Int, 0, GetRecording,
                                                   nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
                                                   nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
    s_chosen            = RecorderSettingsStore::current().config;
    reload_configs();
}

void Recorder::shutdown()
{
    stop();
    if (s_recording_dataref)
        XPLMUnregisterDataAccessor(s_recording_dataref);
    s_recording_dataref = nullptr;
}

void Recorder::reload_configs()
{
    s_library.load(XPlanePaths::shipped_configs(), XPlanePaths::user_directory());
    for (const ConfigEntry &entry : s_library.entries())
    {
        for (const std::string &error : entry.parsed.errors)
            log("CONFIG PROBLEM " + utf8_string(entry.path) + ": " + error);
    }
    // A recording keeps the config it started with; the new one applies to the next.
    if (!s_recording)
        apply_chosen();
}

const ConfigLibrary &Recorder::library() { return s_library; }

bool Recorder::choose_config(const std::string &name)
{
    if (s_recording || !s_library.find(name))
        return false;
    s_chosen                                = name;
    RecorderSettingsStore::current().config = name;
    apply_chosen();
    return true;
}

const ConfigEntry *Recorder::chosen_config() { return s_library.find(s_chosen); }

const std::vector<BoundDataref> &Recorder::columns() { return s_columns; }

const std::vector<BoundDataref> &Recorder::metadata() { return s_metadata; }

void Recorder::aircraft_loaded()
{
    resolve_all(s_columns);
    resolve_all(s_metadata);
}

bool Recorder::start()
{
    if (s_recording)
        return true;
    const ConfigEntry *entry = chosen_config();
    if (!entry)
    {
        s_problem = "no config chosen";
        return false;
    }
    if (!entry->parsed.ok())
    {
        s_problem = "config " + entry->name + " has errors";
        return false;
    }

    // From scratch: whatever was bound may belong to an aircraft or an add-on load that is gone.
    resolve_all(s_columns);
    resolve_all(s_metadata);

    const std::filesystem::path directory = XPlanePaths::output();
    std::error_code             error;
    std::filesystem::create_directories(directory, error);
    s_file_name                        = entry->parsed.config.file_prefix + "_" + timestamp() + ".csv";
    const std::filesystem::path target = directory / utf8_path(s_file_name);
    s_file.open(target, std::ios::out | std::ios::trunc);
    if (!s_file.is_open())
    {
        s_problem = "could not open " + utf8_string(target);
        log(s_problem);
        s_file_name.clear();
        return false;
    }

    s_file << recorder_metadata(*entry);
    s_file << CsvFormat::metadata_block(client_metadata());
    s_file << header();

    s_problem.clear();
    s_events.clear();
    s_clock        = SampleClock(entry->parsed.config.rate_hz);
    s_elapsed      = 0.0;
    s_since_row    = 0.0;
    s_since_flush  = 0.0;
    s_since_lookup = 0.0;
    s_rows         = 0;
    s_markers      = 0;
    s_recording    = true;
    write_row("START", 0.0);
    s_file.flush();
    log("Recording to " + utf8_string(target));
    return true;
}

void Recorder::stop()
{
    if (!s_recording)
        return;
    std::string event = s_events.take();
    event             = event.empty() ? "STOP" : event + "; STOP";
    write_row(event, s_since_row);
    s_recording = false;
    s_file.close();
    log("Recorded " + std::to_string(s_rows) + " rows to " + s_file_name);
    XPLMSendMessageToPlugin(XPLM_NO_PLUGIN_ID, RecorderProtocol::kMessageRecordingStopped, nullptr);
}

void Recorder::toggle() { s_recording ? stop() : static_cast<void>(start()); }

bool Recorder::is_recording() { return s_recording; }

const std::string &Recorder::last_problem() { return s_problem; }

void Recorder::add_marker()
{
    if (!s_recording)
        return;
    ++s_markers;
    s_events.add("MARKER " + std::to_string(s_markers));
}

void Recorder::note_event(const std::string &event)
{
    if (s_recording)
        s_events.add(event);
}

void Recorder::add_metadata(const std::string &text)
{
    if (!s_collecting_metadata)
        return;
    s_client_metadata += text;
    if (!text.empty() && text.back() != '\n')
        s_client_metadata += '\n';
}

bool Recorder::has_labels() { return s_labels.enabled(); }

const std::vector<std::string> &Recorder::label_values() { return s_labels.values(); }

const std::string &Recorder::label() { return s_labels.current(); }

// Every change of label writes an event of the column's name in capitals ("MANOEUVRE
// hover"), so a mislabelled stretch stays recoverable and a repeated attempt has a boundary.
void Recorder::set_label(const std::string &label)
{
    if (!s_labels.select(label))
        return;
    remember_label();
    const ConfigEntry *entry = chosen_config();
    std::string        word  = entry ? entry->parsed.config.labels.column : "label";
    for (char &character : word)
        character = static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
    note_event(word + " " + s_labels.current());
}

void Recorder::step_label(int direction)
{
    if (!s_labels.enabled())
        return;
    LabelCycle next = s_labels;
    next.step(direction);
    set_label(next.current());
}

void Recorder::restart_label() { set_label(s_labels.current()); }

void Recorder::update(float delta_seconds)
{
    if (!s_recording)
        return;
    s_elapsed += delta_seconds;
    s_since_row += delta_seconds;
    s_since_flush += delta_seconds;

    s_since_lookup += delta_seconds;
    if (s_since_lookup >= kResolveRetrySeconds)
    {
        resolve_missing(s_columns);
        s_since_lookup = 0.0;
    }

    if (!s_clock.due(delta_seconds))
        return;
    write_row(s_events.take(), s_since_row);
    s_since_row = 0.0;

    if (s_since_flush < kFlushIntervalSeconds)
        return;
    s_file.flush();
    s_since_flush = 0.0;
}

double Recorder::elapsed_seconds() { return s_elapsed; }

std::size_t Recorder::row_count() { return s_rows; }

std::size_t Recorder::marker_count() { return s_markers; }

std::string Recorder::file_name() { return s_file_name; }
