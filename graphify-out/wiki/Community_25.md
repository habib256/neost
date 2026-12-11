# Community 25

> 74 nodes

## Key Concepts

- **MidiAcia** (63 connections) — `src/io/MidiAcia.hpp`
- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **MidiAcia.cpp** (21 connections) — `src/io/MidiAcia.cpp`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (12 connections) — `src/io/MidiAcia.hpp`
- **.serialize()** (12 connections) — `src/io/MidiAcia.hpp`
- **7. IKBD / ACIA / MIDI (acia.c, ikbd.c, midi.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **.advanceMicrowire()** (7 connections) — `src/core/DmaSound.hpp`
- **MidiAcia::onRxPace()** (7 connections) — `src/io/MidiAcia.cpp`
- **.setMidiSinkTimed()** (7 connections) — `src/io/MidiAcia.hpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **DmaSound::catchUpMicrowire()** (6 connections) — `src/core/DmaSound.cpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **App::midiRingApply()** (5 connections) — `src/gui/App.cpp`
- **MidiAcia::armRxPace()** (5 connections) — `src/io/MidiAcia.cpp`
- **.setScheduler()** (5 connections) — `src/io/MidiAcia.hpp`
- **Mfp** (4 connections) — `src/io/MidiAcia.hpp`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- **.txData()** (4 connections) — `src/io/MidiAcia.hpp`
- **.setAciaLineMidi()** (4 connections) — `src/io/Mfp.hpp`
- **MidiAcia::armTx()** (4 connections) — `src/io/MidiAcia.cpp`
- *... and 49 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (18 shared connections)
- [Community 467](Community_467.md) (12 shared connections)
- [Community 51](Community_51.md) (11 shared connections)
- [Community 7](Community_7.md) (11 shared connections)
- [Community 13](Community_13.md) (8 shared connections)
- [Community 621](Community_621.md) (6 shared connections)
- [Community 352](Community_352.md) (5 shared connections)
- [Community 102](Community_102.md) (5 shared connections)
- [Community 245](Community_245.md) (4 shared connections)
- [Community 189](Community_189.md) (4 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 24](Community_24.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Scheduler.hpp`
- `src/gui/App.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 125 (50%)
- INFERRED: 126 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*