# Community 101

> 87 nodes

## Key Concepts

- **main()** (98 connections) — `src/headless/main_headless.cpp`
- **Rewind** (33 connections) — `src/core/Rewind.hpp`
- **runDueFrames()** (33 connections) — `src/gui/AppLoop.cpp`
- **Tracer** (25 connections) — `src/core/Tracer.hpp`
- **.onFrame()** (16 connections) — `src/core/Rewind.hpp`
- **.stepBack()** (16 connections) — `src/core/Rewind.hpp`
- **.blocker()** (15 connections) — `src/core/Rewind.hpp`
- **testMediaState()** (12 connections) — `tests/libretro_frontier_logic.cpp`
- **Rewind.cpp** (11 connections) — `src/core/Rewind.cpp`
- **Snap** (8 connections) — `src/core/Rewind.hpp`
- **App::midiInApply()** (7 connections) — `src/gui/App.cpp`
- **.count()** (7 connections) — `src/core/Rewind.hpp`
- **.setBudget()** (6 connections) — `src/core/Rewind.hpp`
- **.breakHit()** (5 connections) — `src/io/Dsp56001.hpp`
- **.open()** (5 connections) — `src/core/Tracer.hpp`
- **.debugBreakHit()** (5 connections) — `src/core/Machine.hpp`
- **argInt()** (5 connections) — `src/headless/main_headless.cpp`
- **.acsiActive()** (4 connections) — `src/io/Fdc.hpp`
- **.delivered()** (4 connections) — `src/audio/MidiInHost.hpp`
- **.dropped()** (4 connections) — `src/audio/MidiInHost.hpp`
- **.isOpen()** (4 connections) — `src/audio/MidiInHost.hpp`
- **Rewind::bytes()** (4 connections) — `src/core/Rewind.cpp`
- **argHex()** (4 connections) — `src/headless/main_headless.cpp`
- **argU32()** (4 connections) — `src/headless/main_headless.cpp`
- **badArg()** (4 connections) — `src/headless/main_headless.cpp`
- *... and 62 more nodes in this community*

## Relationships

- [Community 214](Community_214.md) (15 shared connections)
- [Community 10](Community_10.md) (15 shared connections)
- [Community 550](Community_550.md) (14 shared connections)
- [Community 41](Community_41.md) (10 shared connections)
- [Community 288](Community_288.md) (9 shared connections)
- [Community 291](Community_291.md) (9 shared connections)
- [Community 220](Community_220.md) (8 shared connections)
- [Community 32](Community_32.md) (7 shared connections)
- [Community 8](Community_8.md) (7 shared connections)
- [Community 93](Community_93.md) (7 shared connections)
- [Community 172](Community_172.md) (6 shared connections)
- [Community 224](Community_224.md) (5 shared connections)

## Source Files

- `src/audio/MidiInHost.hpp`
- `src/audio/MidiOutHost.hpp`
- `src/core/Machine.hpp`
- `src/core/Rewind.cpp`
- `src/core/Rewind.hpp`
- `src/core/Tracer.cpp`
- `src/core/Tracer.hpp`
- `src/gui/App.cpp`
- `src/gui/AppLoop.cpp`
- `src/headless/main_headless.cpp`
- `src/io/Dsp56001.hpp`
- `src/io/Fdc.hpp`
- `tests/libretro_frontier_logic.cpp`

## Audit Trail

- EXTRACTED: 171 (54%)
- INFERRED: 148 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*