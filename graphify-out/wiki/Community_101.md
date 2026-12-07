# Community 101

> 115 nodes

## Key Concepts

- **main()** (98 connections) — `src/headless/main_headless.cpp`
- **MidiRing** (40 connections) — `src/net/MidiRing.hpp`
- **runDueFrames()** (33 connections) — `src/gui/AppLoop.cpp`
- **Rewind** (29 connections) — `src/core/Rewind.hpp`
- **syncConfigUi()** (19 connections) — `src/gui/AppLoop.cpp`
- **.onFrame()** (16 connections) — `src/core/Rewind.hpp`
- **.stepBack()** (16 connections) — `src/core/Rewind.hpp`
- **.blocker()** (15 connections) — `src/core/Rewind.hpp`
- **testMediaState()** (12 connections) — `tests/libretro_frontier_logic.cpp`
- **main()** (11 connections) — `tests/midi_ring_logic.cpp`
- **Rewind.cpp** (11 connections) — `src/core/Rewind.cpp`
- **.setEnabled()** (8 connections) — `src/core/Rewind.hpp`
- **Stats** (7 connections) — `src/net/MidiRing.hpp`
- **Snap** (7 connections) — `src/core/Rewind.hpp`
- **.parseSpec()** (7 connections) — `src/net/MidiRing.hpp`
- **App::midiInApply()** (7 connections) — `src/gui/App.cpp`
- **.active()** (7 connections) — `src/io/GemdosHd.hpp`
- **.ingest()** (6 connections) — `src/net/MidiRing.hpp`
- **.sendByte()** (6 connections) — `src/net/MidiRing.hpp`
- **argKeys()** (6 connections) — `src/headless/main_headless.cpp`
- **stScancode()** (6 connections) — `src/headless/main_headless.cpp`
- **ingestChecks()** (6 connections) — `tests/midi_ring_logic.cpp`
- **.encode()** (5 connections) — `src/net/MidiRing.hpp`
- **.tryPop()** (5 connections) — `src/net/MidiRing.hpp`
- **App::midiRingApply()** (5 connections) — `src/gui/App.cpp`
- *... and 90 more nodes in this community*

## Relationships

- [Community 214](Community_214.md) (19 shared connections)
- [Community 550](Community_550.md) (18 shared connections)
- [Community 41](Community_41.md) (13 shared connections)
- [Community 172](Community_172.md) (11 shared connections)
- [Community 291](Community_291.md) (11 shared connections)
- [Community 10](Community_10.md) (11 shared connections)
- [Community 220](Community_220.md) (9 shared connections)
- [Community 87](Community_87.md) (8 shared connections)
- [Community 48](Community_48.md) (8 shared connections)
- [Community 413](Community_413.md) (7 shared connections)
- [Community 93](Community_93.md) (7 shared connections)
- [Community 44](Community_44.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/audio/MidiInHost.hpp`
- `src/audio/MidiOutHost.hpp`
- `src/core/Machine.hpp`
- `src/core/Rewind.cpp`
- `src/core/Rewind.hpp`
- `src/gui/App.cpp`
- `src/gui/AppLoop.cpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.hpp`
- `src/net/HayesModem.hpp`
- `src/net/MidiRing.cpp`
- `src/net/MidiRing.hpp`
- `tests/libretro_frontier_logic.cpp`
- `tests/midi_ring_logic.cpp`

## Audit Trail

- EXTRACTED: 210 (53%)
- INFERRED: 185 (47%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*