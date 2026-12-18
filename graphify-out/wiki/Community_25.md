# Community 25

> 93 nodes

## Key Concepts

- **MidiAcia** (57 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia.cpp** (22 connections) — `src/io/MidiAcia.cpp`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **testMidiZones()** (17 connections) — `tests/selftest_logic.cpp`
- **Rig** (12 connections) — `tests/midi_irq_timing_logic.cpp`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.Rig()** (10 connections) — `tests/midi_irq_timing_logic.cpp`
- **.reset()** (10 connections) — `src/io/MidiAcia.hpp`
- **Passes d'audit et chasses aux bugs** (10 connections) — `docs/IMPLEMENTED.md`
- **DmaEvent** (9 connections) — `src/core/DmaSound.hpp`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **.tryPop()** (7 connections) — `src/audio/MidiInHost.hpp`
- **App::midiInApply()** (7 connections) — `src/gui/App.cpp`
- **MidiAcia::onRxPace()** (7 connections) — `src/io/MidiAcia.cpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **RegEvent** (5 connections) — `src/core/YM2149.hpp`
- **** (5 connections) — `src/io/MidiAcia.cpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia::armRxPace()** (5 connections) — `src/io/MidiAcia.cpp`
- **.setScheduler()** (5 connections) — `src/io/MidiAcia.hpp`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- *... and 68 more nodes in this community*

## Relationships

- [Community 7](Community_7.md) (13 shared connections)
- [Community 592](Community_592.md) (13 shared connections)
- [Community 6](Community_6.md) (11 shared connections)
- [Community 405](Community_405.md) (8 shared connections)
- [Community 141](Community_141.md) (7 shared connections)
- [Community 290](Community_290.md) (6 shared connections)
- [Community 292](Community_292.md) (4 shared connections)
- [Community 220](Community_220.md) (4 shared connections)
- [Community 233](Community_233.md) (3 shared connections)
- [Community 47](Community_47.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/IMPLEMENTED.md`
- `src/audio/MidiInHost.hpp`
- `src/audio/MidiOutHost.hpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `src/gui/App.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`
- `tests/midi_irq_timing_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 149 (60%)
- INFERRED: 101 (40%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*