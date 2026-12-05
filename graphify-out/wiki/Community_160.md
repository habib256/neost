# Community 160

> 76 nodes

## Key Concepts

- **main()** (97 connections) — `src/headless/main_headless.cpp`
- **runDueFrames()** (33 connections) — `src/gui/AppLoop.cpp`
- **Rewind** (29 connections) — `src/core/Rewind.hpp`
- **mixEmulatedFrame()** (20 connections) — `src/core/AudioMix.cpp`
- **.onFrame()** (16 connections) — `src/core/Rewind.hpp`
- **.stepBack()** (16 connections) — `src/core/Rewind.hpp`
- **.blocker()** (15 connections) — `src/core/Rewind.hpp`
- **testMediaState()** (12 connections) — `tests/libretro_frontier_logic.cpp`
- **Rewind.cpp** (11 connections) — `src/core/Rewind.cpp`
- **.setEnabled()** (8 connections) — `src/core/Rewind.hpp`
- **FrameMixBuffers** (7 connections) — `src/core/AudioMix.hpp`
- **Snap** (7 connections) — `src/core/Rewind.hpp`
- **.tryPop()** (7 connections) — `src/audio/MidiInHost.hpp`
- **App::midiInApply()** (7 connections) — `src/gui/App.cpp`
- **.device()** (6 connections) — `src/io/Isp1160.hpp`
- **argKeys()** (6 connections) — `src/headless/main_headless.cpp`
- **stScancode()** (6 connections) — `src/headless/main_headless.cpp`
- **.tryPop()** (5 connections) — `src/net/MidiRing.hpp`
- **.setBudget()** (5 connections) — `src/core/Rewind.hpp`
- **argInt()** (5 connections) — `src/headless/main_headless.cpp`
- **.poll()** (4 connections) — `src/net/MidiRing.hpp`
- **.clearEvents()** (4 connections) — `src/core/DmaSound.hpp`
- **.acsiActive()** (4 connections) — `src/io/Fdc.hpp`
- **.lastLoadReset()** (4 connections) — `src/core/Machine.hpp`
- **.delivered()** (4 connections) — `src/audio/MidiInHost.hpp`
- *... and 51 more nodes in this community*

## Relationships

- [Community 116](Community_116.md) (21 shared connections)
- [Community 508](Community_508.md) (18 shared connections)
- [Community 10](Community_10.md) (15 shared connections)
- [Community 214](Community_214.md) (13 shared connections)
- [Community 220](Community_220.md) (10 shared connections)
- [Community 253](Community_253.md) (10 shared connections)
- [Community 40](Community_40.md) (10 shared connections)
- [Community 228](Community_228.md) (8 shared connections)
- [Community 44](Community_44.md) (7 shared connections)
- [Community 51](Community_51.md) (7 shared connections)
- [Community 319](Community_319.md) (6 shared connections)
- [Community 293](Community_293.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/audio/MidiInHost.hpp`
- `src/audio/MidiOutHost.hpp`
- `src/core/AudioMix.cpp`
- `src/core/AudioMix.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/Rewind.cpp`
- `src/core/Rewind.hpp`
- `src/core/YM2149.hpp`
- `src/gui/App.cpp`
- `src/gui/AppLoop.cpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.hpp`
- `src/io/Isp1160.hpp`
- `src/net/MidiRing.hpp`
- `tests/libretro_frontier_logic.cpp`

## Audit Trail

- EXTRACTED: 157 (47%)
- INFERRED: 174 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*