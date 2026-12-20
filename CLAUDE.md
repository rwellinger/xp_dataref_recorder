# CLAUDE.md — xp_dataref_recorder

X-Plane 12 Plugin **„Welly's Dataref Recorder“**: zeichnet die Datarefs einer JSON-Konfiguration
als CSV auf, Start/Stop, Marker und Label auf Joystick-Knöpfen. Abgespalten aus dem Recorder von
`xp_heli_assistent`, damit er **ohne den Assistenten** läuft: steht der Verdacht, dass ein Plugin
in die Daten greift, wird es nicht geladen, und der Recorder zeichnet dieselben Datarefs auf.
Benutzung, Schema und Protokoll: `README.md`.

## Konfigurationen schreiben (die häufigste Aufgabe)

- Eigene Configs gehören nach `<X-Plane 12>/Output/preferences/xp_dataref_recorder/<name>.json`,
  nie in den Plugin-Baum (den überschreibt ein Update). `configs/` im Repo ist nur, was wir ausliefern;
  `tests/test_shipped_configs.cpp` prüft, dass jede davon fehlerfrei lädt.
- **Dataref-Pfade nie ungeprüft aus Doku oder Vermutung übernehmen** — zur Laufzeit gegen den
  laufenden Sim prüfen (DataRefTool, Web API Port 8086, nicht im Flug pollen) oder aus einem
  geprüften Profil des Heli-Assistenten übernehmen. Das Fenster listet, was nicht gefunden wurde.
- Spaltennamen mit Einheit (`_deg`, `_kt`, `_ms`, `_m`), `precision` nach Bedarf statt Default 5.
  Ein `"comment"` je Spalte sagt, wozu sie da ist.

## Regeln

- **Leer heisst „nicht gelesen“, nie 0** — ein fehlendes Dataref, NaN, ein Index ausserhalb.
- **Der Parser ist streng**: ein unbekannter Schlüssel ist ein Fehler, kein stiller Default.
- **Abgetastet wird vor dem Flugmodell** (Werte des Frames davor, nach allen Post-FM-Callbacks).
  Nur so gehören die Datarefs eines Clients, der nach dem Flugmodell schreibt, und die des Sims
  zum selben Frame, egal in welcher Reihenfolge X-Plane die Plugins ruft.
- **Das Protokoll ist `src/link/recorder_protocol.hpp`**, ein Client kopiert ihn wörtlich. Message-Ids
  und Signatur ändern heisst jeden Client brechen — nur additiv erweitern.
- **Keine Abhängigkeit auf einen Client.** Der Recorder kennt keine Heli-Begriffe; was ein Client in
  den Zeilen haben will, veröffentlicht er als eigene Datarefs.

## Struktur

`src/` ist die Include-Wurzel. `config/`, `recording/{csv_format,event_buffer,sample_clock,label_cycle}`,
`settings/recorder_settings_text.cpp` sind SDK-frei und getestet; `sim/dataref_reader` ist die
einzige Stelle mit `XPLMDataRef`; `ui/` zeichnet nur. Code Quality wie im Heli-Assistenten
(kleine Funktionen, Early Returns, Kommentare nur fürs Warum, String-Literale ASCII). Build:
`make setup build test lint format-check`.
