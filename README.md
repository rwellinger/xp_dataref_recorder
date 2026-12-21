# Welly's Dataref Recorder

X-Plane 12 plugin that records the datarefs named in a JSON config to CSV, one row per frame
(or at a set rate), with start/stop, markers and an optional label column on joystick buttons.

Made for measuring helicopters: porting an aircraft from XP11 to XP12, onboarding a helicopter
for [Welly's Heli Assistent](https://github.com/rwellinger/xp_heli_assistent), or any question
that a flight can answer. It stands alone: when another plugin is suspected of touching the
data, that plugin is simply not loaded, and the recorder records the same datarefs.

## Install

One ZIP serves macOS (Apple Silicon and Intel), Windows and Linux (x86_64, Ubuntu 22.04 or
newer). The Linux build passes the unit tests but has not been tried in the sim; reports are
welcome.

Copy the `xp_dataref_recorder` folder into `<X-Plane 12>/Resources/plugins/`. On macOS clear the
quarantine flag of a downloaded ZIP:

    xattr -dr com.apple.quarantine "<X-Plane 12>/Resources/plugins/xp_dataref_recorder"

Building from source: `make setup`, `make build`, `make test`, `make install`.

What changed in each version: [`RELEASE.md`](RELEASE.md).

## Use

**Plugins > Dataref Recorder > Recorder** opens the window: choose a config, check that its
datarefs were found, start, stop. Every action is also a command for a joystick button:

| Command | Does |
|---|---|
| `xp_dataref_recorder/toggle` | start / stop |
| `xp_dataref_recorder/marker` | event `MARKER n` on the next row |
| `xp_dataref_recorder/label_next`, `label_prev` | step the label |
| `xp_dataref_recorder/label_restart` | same label, new attempt (event on the next row) |
| `xp_dataref_recorder/window` | the window |

With the window closed, "Recorder: REC started" and the like appear over the sim for a few
seconds, and `REC 01:23 <label>` stays on screen while recording. Both can be switched off in
the window.

## Where things are

| What | Where |
|---|---|
| Shipped configs (replaced by every update) | `<plugin>/configs/*.json` |
| Your configs, `recorder.cfg` | `<X-Plane 12>/Output/preferences/xp_dataref_recorder/` |
| Logs | `<X-Plane 12>/Output/xp_dataref_recorder/<file_prefix>_<date>_<time>.csv` |

A config of yours with the same file name as a shipped one replaces it. **Reload** in the window
reads every config again without restarting the sim.

## The config

```json
{
  "name": "port_check",
  "description": "What this recording is for.",
  "file_prefix": "port_check",
  "rate_hz": 0,
  "labels": { "column": "label", "values": ["none", "hover", "climb"] },
  "metadata": [
    { "key": "acf_icao", "dataref": "sim/aircraft/view/acf_ICAO", "type": "bytes" }
  ],
  "columns": [
    { "column": "pitch_deg", "dataref": "sim/flightmodel/position/theta", "precision": 3 },
    { "column": "rotor_rpm", "dataref": "sim/cockpit2/engine/indicators/prop_speed_rpm", "index": 0 }
  ]
}
```

| Key | Meaning | Default |
|---|---|---|
| `name` | name of the config | the file's stem |
| `description` | shown in the window | empty |
| `file_prefix` | start of the log's file name | `name` |
| `rate_hz` | rows per second; `0` = every frame | `0` |
| `labels.column`, `labels.values` | optional label column and its words | none |
| `metadata[]` | read once at start, written as `# key = value` | none |
| `columns[]` | read every row | at least one |

Per dataref (`metadata` uses `key`, `columns` uses `column`):

| Key | Meaning | Default |
|---|---|---|
| `dataref` | the dataref's path | required |
| `index` | element of an array dataref | scalar |
| `precision` | decimals of a float or double (0 to 9); ints are written whole | `5` |
| `type` | `auto`, `int`, `float`, `double`, `bytes` (a string dataref) | `auto` |

`// comments` and a `"comment"` key are allowed everywhere. Everything else is strict: an
unknown key, a duplicate column or a name that would need quoting in the CSV is an error, shown
in the window and in `Log.txt`, and such a config cannot be recorded with. Names are letters,
digits, `_`, `-` and `.`.

A dataref that is not found, or is not readable as asked, is listed in the window and its column
stays **empty** in every row, never `0`. Add-ons register datarefs when they please: the missing
ones are looked for again every second while recording, and all of them again when an aircraft
loads.

## The log

```
# xp_dataref_recorder log
# recorder = xp_dataref_recorder 0.1.0
# recorded = 2026-12-20_14-03-11
# config = port_check
# xplane = 120400
# fm_per_frame = 2
# os = macos arm64
# acf_file = EC135.acf
# acf_icao = EC35
...lines from other plugins, see below...
seconds,delta_seconds,paused,event,label,pitch_deg,rotor_rpm
0.0000,0.0000,0,START,none,2.105,395.0
```

The first four columns (and the label column, if configured) are always there: time since start,
time since the row before, whether the sim was paused, and the events of that row (`START`,
`STOP`, `MARKER n`, `LABEL hover`, and whatever other plugins sent), joined with `; `. Numbers
use a decimal point whatever the system's locale. An empty field is a value that could not be
read.

Rows are sampled **before the flight model**, so every plugin has finished the frame before:
what a plugin wrote after the flight model and the sim's own datarefs belong to the same frame.

## For other plugins

A plugin can put events into the event column and lines into the metadata block. The contract is
the header [`src/link/recorder_protocol.hpp`](src/link/recorder_protocol.hpp), which a client
copies verbatim. In short:

- find the recorder with `XPLMFindPluginBySignature("thWelly.xp_dataref_recorder")`; not found =
  nobody listens, send nothing;
- `xp_dataref_recorder/recording` (int dataref) is 1 while recording;
- send an event: `XPLMSendMessageToPlugin(recorder, 0x57524301, (void *)"text")`;
- on message `0x57524310` (recording started, broadcast) answer with
  `XPLMSendMessageToPlugin(recorder, 0x57524302, (void *)"key = value\n...")` from inside the
  handler: those lines go into the metadata block;
- `0x57524311` is broadcast when the file is closed.

Values a plugin wants in the rows it publishes as its own datarefs; a config names them like any
other.
