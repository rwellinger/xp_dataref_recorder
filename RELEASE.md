### Welly's Dataref Recorder for X-Plane 12

Native plugin for **macOS (Apple Silicon and Intel)**, **Windows** and **Linux (x86_64)**. Records the datarefs you name in a JSON file to CSV, one row per frame or at a set rate.

### What's New in v0.1.0

  - **First release.** The recorder used to be part of *Welly's Heli Assistent*. It is now a plugin of its own and runs with or without the assistant.
    - **You choose what is recorded** — a JSON config names the datarefs, the columns and the rate. `helicopter_basic` is included as a starting point: controls, attitude, speeds, rotor, engine and wind.
    - **Works from joystick buttons** — start/stop, marker and label are commands under `xp_dataref_recorder/...`. Short messages and a `REC` display over the sim show what is happening; both can be switched off.
    - **Labels** — name the parts of a flight (hover, climb, approach, ...) while recording, and find them again in their own CSV column.
    - **Nothing is made up** — a dataref that cannot be read is listed in the window, and its column stays empty, never `0`.
    - **Open to other plugins** — they can add events and metadata to a recording. See the README.

### Known Limitations

  - The Linux build has not been tried in the sim yet. Reports are welcome.

### Installation

  Unzip and copy the `xp_dataref_recorder` folder into `<X-Plane 12>/Resources/plugins/` (or `xplaunchData/Plugins/` with XLauncher). Your own configs and settings live in `Output/preferences/xp_dataref_recorder/`, recordings in `Output/xp_dataref_recorder/`; an update touches neither. On macOS, see the README in the ZIP for clearing the quarantine flag.
