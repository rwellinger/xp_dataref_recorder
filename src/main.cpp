/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#include "link/recorder_protocol.hpp"
#include "recording/recorder.hpp"
#include "settings/recorder_settings.hpp"
#include "ui/about_window.hpp"
#include "ui/recorder_window.hpp"
#include "ui/screen_message.hpp"
#include "ui/theme.hpp"
#include <XPLM/XPLMMenus.h>
#include <XPLM/XPLMPlugin.h>
#include <XPLM/XPLMProcessing.h>
#include <XPLM/XPLMUtilities.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace
{
struct Command
{
    const char           *name;
    const char           *description;
    XPLMCommandCallback_f handler;
    XPLMCommandRef        ref = nullptr;
};

XPLMFlightLoopID s_flight_loop = nullptr;
XPLMMenuID       s_menu        = nullptr;
int              s_window_item = 0;
int              s_about_item  = 0;

// Said over the sim when the pilot asked for it on a button: with the window closed there is
// no other way to know the recorder heard.
void say(const std::string &text)
{
    if (RecorderSettingsStore::current().screen_messages)
        ScreenMessage::show(text.c_str());
}

void say_label() { say("label " + Recorder::label()); }

int CmdToggle(XPLMCommandRef, XPLMCommandPhase phase, void *)
{
    if (phase != xplm_CommandBegin)
        return 1;
    if (Recorder::is_recording())
    {
        Recorder::stop();
        say("stopped, " + std::to_string(Recorder::row_count()) + " rows");
    }
    else if (Recorder::start())
        say("REC started");
    else
        say("not started: " + Recorder::last_problem());
    return 1;
}

int CmdMarker(XPLMCommandRef, XPLMCommandPhase phase, void *)
{
    if (phase != xplm_CommandBegin)
        return 1;
    Recorder::add_marker();
    say(Recorder::is_recording() ? "marker " + std::to_string(Recorder::marker_count()) : "marker: not recording");
    return 1;
}

int CmdLabelNext(XPLMCommandRef, XPLMCommandPhase phase, void *)
{
    if (phase == xplm_CommandBegin && Recorder::has_labels())
    {
        Recorder::step_label(1);
        say_label();
    }
    return 1;
}

int CmdLabelPrev(XPLMCommandRef, XPLMCommandPhase phase, void *)
{
    if (phase == xplm_CommandBegin && Recorder::has_labels())
    {
        Recorder::step_label(-1);
        say_label();
    }
    return 1;
}

int CmdLabelRestart(XPLMCommandRef, XPLMCommandPhase phase, void *)
{
    if (phase == xplm_CommandBegin && Recorder::has_labels())
    {
        Recorder::restart_label();
        say_label();
    }
    return 1;
}

int CmdWindow(XPLMCommandRef, XPLMCommandPhase phase, void *)
{
    if (phase == xplm_CommandBegin)
        RecorderWindow::toggle();
    return 1;
}

Command s_commands[] = {
    {"xp_dataref_recorder/toggle", "Dataref recording on/off", CmdToggle},
    {"xp_dataref_recorder/marker", "Mark this moment in the log", CmdMarker},
    {"xp_dataref_recorder/label_next", "Next label", CmdLabelNext},
    {"xp_dataref_recorder/label_prev", "Previous label", CmdLabelPrev},
    {"xp_dataref_recorder/label_restart", "New attempt at the same label", CmdLabelRestart},
    {"xp_dataref_recorder/window", "Toggle the recorder window", CmdWindow},
};

void MenuHandler(void *, void *item)
{
    if (item == &s_window_item)
        RecorderWindow::toggle();
    else if (item == &s_about_item)
        AboutWindow::toggle();
}

void show_badge()
{
    if (!Recorder::is_recording() || !RecorderSettingsStore::current().rec_badge)
        return;
    const int seconds = static_cast<int>(Recorder::elapsed_seconds());
    char      text[160];
    std::snprintf(text, sizeof(text), "REC %02d:%02d  %s", seconds / 60, seconds % 60, Recorder::label().c_str());
    ScreenMessage::warn(text, Theme::kRed);
}

// Before the flight model: every plugin has finished the frame before, so what a client
// wrote after the flight model and the sim's own datarefs belong to the same frame.
float FlightLoop(float elapsed_since_last_call, float, int, void *)
{
    Recorder::update(elapsed_since_last_call);
    show_badge();
    ScreenMessage::refresh();
    RecorderWindow::sync_visibility();
    return -1.f;
}
} // namespace

PLUGIN_API int XPluginStart(char *outName, char *outSig, char *outDesc)
{
    XPLMEnableFeature("XPLM_USE_NATIVE_PATHS", 1);
    std::snprintf(outName, 255, "Welly's Dataref Recorder v%s", XP_DATAREF_RECORDER_VERSION);
    std::strncpy(outSig, RecorderProtocol::kSignature, 255);
    std::snprintf(outDesc, 255, "Records datarefs named in a JSON config to CSV v%s", XP_DATAREF_RECORDER_VERSION);

    // Must never throw: an exception out of here takes X-Plane down before the next plugin.
    try
    {
        RecorderSettingsStore::load();
        Recorder::init();
        RecorderWindow::init();
        AboutWindow::init();

        for (Command &command : s_commands)
        {
            command.ref = XPLMCreateCommand(command.name, command.description);
            XPLMRegisterCommandHandler(command.ref, command.handler, 1, nullptr);
        }

        const int item = XPLMAppendMenuItem(XPLMFindPluginsMenu(), "Dataref Recorder", nullptr, 0);
        s_menu         = XPLMCreateMenu("Dataref Recorder", XPLMFindPluginsMenu(), item, MenuHandler, nullptr);
        XPLMAppendMenuItem(s_menu, "Recorder", &s_window_item, 0);
        XPLMAppendMenuSeparator(s_menu);
        XPLMAppendMenuItem(s_menu, "About...", &s_about_item, 0);

        XPLMCreateFlightLoop_t loop{};
        loop.structSize   = sizeof(loop);
        loop.phase        = xplm_FlightLoop_Phase_BeforeFlightModel;
        loop.callbackFunc = FlightLoop;
        s_flight_loop     = XPLMCreateFlightLoop(&loop);
        XPLMScheduleFlightLoop(s_flight_loop, -1.f, 1);

        XPLMDebugString((std::string("[xp_dataref_recorder] *** xp_dataref_recorder v") + XP_DATAREF_RECORDER_VERSION +
                         " by thWelly ***\n")
                            .c_str());
        return 1;
    }
    catch (const std::exception &error)
    {
        XPLMDebugString(
            ("[xp_dataref_recorder] FATAL: XPluginStart threw: " + std::string(error.what()) + "\n").c_str());
        return 0;
    }
    catch (...)
    {
        XPLMDebugString("[xp_dataref_recorder] FATAL: XPluginStart threw an unknown exception\n");
        return 0;
    }
}

PLUGIN_API void XPluginStop()
{
    if (s_flight_loop)
        XPLMDestroyFlightLoop(s_flight_loop);
    s_flight_loop = nullptr;
    for (Command &command : s_commands)
    {
        if (command.ref)
            XPLMUnregisterCommandHandler(command.ref, command.handler, 1, nullptr);
    }
    s_menu = nullptr;

    // First: a half-written log is still worth having.
    Recorder::shutdown();
    RecorderWindow::stop();
    AboutWindow::stop();
    ScreenMessage::stop();
    RecorderSettingsStore::save();
}

PLUGIN_API int XPluginEnable() { return 1; }

PLUGIN_API void XPluginDisable() { Recorder::stop(); }

PLUGIN_API void XPluginReceiveMessage(XPLMPluginID, int message, void *param)
{
    switch (message)
    {
    case RecorderProtocol::kMessageEvent:
        if (param)
            Recorder::note_event(static_cast<const char *>(param));
        return;
    case RecorderProtocol::kMessageMetadata:
        if (param)
            Recorder::add_metadata(static_cast<const char *>(param));
        return;
    case XPLM_MSG_PLANE_LOADED:
        if (reinterpret_cast<intptr_t>(param) == 0)
            Recorder::aircraft_loaded();
        return;
    default:
        return;
    }
}
