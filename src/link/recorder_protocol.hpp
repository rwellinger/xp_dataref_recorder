/*
 * xp_dataref_recorder - X-Plane 12 plugin
 * Copyright (c) 2026 thWelly. MIT License, see LICENSE.
 */

#pragma once

// How another plugin talks to the recorder. The whole contract, in one header that a client
// copies verbatim: there is no library between the two plugins, so a client must not need
// anything but these numbers and the SDK.
//
// Everything is optional on both sides. A recorder without clients records datarefs; a
// client without a recorder sends into the void (XPLMFindPluginBySignature finds nobody, and
// nothing is sent). That is the point of the split: when a client is suspected of touching
// the data, it is simply not loaded.
//
// Messages are plain XPLMSendMessageToPlugin calls, synchronous: an event sent from a
// client's flight loop is in the recorder's buffer before the call returns, and lands on the
// next row the recorder writes. Ids are above 0x00FFFFFF, the range the SDK reserves.
namespace RecorderProtocol
{
// XPLMFindPluginBySignature(kSignature) finds the recorder.
inline constexpr const char *kSignature = "thWelly.xp_dataref_recorder";

// Read-only int dataref: 1 while a recording is open, 0 otherwise. A client that wants to
// know whether its events are heard reads this rather than tracking the two broadcasts below,
// so a client enabled in the middle of a recording knows too.
inline constexpr const char *kRecordingDataref = "xp_dataref_recorder/recording";

// Client -> recorder. param: const char *, one event, UTF-8, NUL-terminated. Written into the
// event column of the next row; several events before that row are joined with "; ". Ignored
// while not recording.
inline constexpr int kMessageEvent = 0x57524301;

// Client -> recorder. param: const char *, metadata lines ("key = value", one per line, a
// leading '#' optional). Accepted only while the recorder is broadcasting
// kMessageRecordingStarted, i.e. sent from inside the client's handler for that message.
inline constexpr int kMessageMetadata = 0x57524302;

// Recorder -> every plugin (broadcast). param: nullptr. The file is open and its header not
// yet written: answer with kMessageMetadata now, to the sender, if there is something the
// log should carry.
inline constexpr int kMessageRecordingStarted = 0x57524310;

// Recorder -> every plugin (broadcast). param: nullptr. The file is closed.
inline constexpr int kMessageRecordingStopped = 0x57524311;
} // namespace RecorderProtocol
