# Community 101

> 104 nodes

## Key Concepts

- **main()** (98 connections) — `src/headless/main_headless.cpp`
- **MidiRing** (40 connections) — `src/net/MidiRing.hpp`
- **runDueFrames()** (33 connections) — `src/gui/AppLoop.cpp`
- **Rewind** (29 connections) — `src/core/Rewind.hpp`
- **.onFrame()** (16 connections) — `src/core/Rewind.hpp`
- **.stepBack()** (16 connections) — `src/core/Rewind.hpp`
- **.blocker()** (15 connections) — `src/core/Rewind.hpp`
- **main()** (11 connections) — `tests/midi_ring_logic.cpp`
- **Rewind.cpp** (11 connections) — `src/core/Rewind.cpp`
- **Stats** (7 connections) — `src/net/MidiRing.hpp`
- **Snap** (7 connections) — `src/core/Rewind.hpp`
- **.tryPop()** (7 connections) — `src/audio/MidiInHost.hpp`
- **.parseSpec()** (7 connections) — `src/net/MidiRing.hpp`
- **App::midiInApply()** (7 connections) — `src/gui/App.cpp`
- **.count()** (7 connections) — `src/core/Rewind.hpp`
- **.ingest()** (6 connections) — `src/net/MidiRing.hpp`
- **.sendByte()** (6 connections) — `src/net/MidiRing.hpp`
- **makeMfpModemPort()** (6 connections) — `src/net/HayesModem.cpp`
- **ingestChecks()** (6 connections) — `tests/midi_ring_logic.cpp`
- **.encode()** (5 connections) — `src/net/MidiRing.hpp`
- **.tryPop()** (5 connections) — `src/net/MidiRing.hpp`
- **.debugBreakHit()** (5 connections) — `src/core/Machine.hpp`
- **.setBudget()** (5 connections) — `src/core/Rewind.hpp`
- **argInt()** (5 connections) — `src/headless/main_headless.cpp`
- **.flush()** (4 connections) — `src/net/MidiRing.hpp`
- *... and 79 more nodes in this community*

## Relationships

- [Community 214](Community_214.md) (20 shared connections)
- [Community 550](Community_550.md) (17 shared connections)
- [Community 41](Community_41.md) (15 shared connections)
- [Community 10](Community_10.md) (14 shared connections)
- [Community 291](Community_291.md) (10 shared connections)
- [Community 12](Community_12.md) (9 shared connections)
- [Community 56](Community_56.md) (8 shared connections)
- [Community 172](Community_172.md) (7 shared connections)
- [Community 93](Community_93.md) (7 shared connections)
- [Community 40](Community_40.md) (7 shared connections)
- [Community 220](Community_220.md) (6 shared connections)
- [Community 32](Community_32.md) (6 shared connections)

## Source Files

- `src/audio/MidiInHost.hpp`
- `src/audio/MidiOutHost.hpp`
- `src/core/Machine.hpp`
- `src/core/Rewind.cpp`
- `src/core/Rewind.hpp`
- `src/gui/App.cpp`
- `src/gui/AppLoop.cpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.hpp`
- `src/net/HayesModem.cpp`
- `src/net/MidiRing.cpp`
- `src/net/MidiRing.hpp`
- `tests/midi_ring_logic.cpp`

## Audit Trail

- EXTRACTED: 191 (54%)
- INFERRED: 162 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*