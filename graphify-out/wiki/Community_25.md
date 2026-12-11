# Community 25

> 82 nodes

## Key Concepts

- **MidiAcia** (63 connections) — `src/io/MidiAcia.hpp`
- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **MidiAcia.cpp** (21 connections) — `src/io/MidiAcia.cpp`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (12 connections) — `src/io/MidiAcia.hpp`
- **.serialize()** (12 connections) — `src/io/MidiAcia.hpp`
- **7. IKBD / ACIA / MIDI (acia.c, ikbd.c, midi.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.advanceMicrowire()** (7 connections) — `src/core/DmaSound.hpp`
- **MidiAcia::onRxPace()** (7 connections) — `src/io/MidiAcia.cpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **DmaSound::catchUpMicrowire()** (6 connections) — `src/core/DmaSound.cpp`
- **.rdMidi()** (5 connections) — `src/core/Bus.hpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **DmaSound::onMicrowireShift()** (5 connections) — `src/core/DmaSound.cpp`
- **MidiAcia::armRxPace()** (5 connections) — `src/io/MidiAcia.cpp`
- **.setScheduler()** (5 connections) — `src/io/MidiAcia.hpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mfp** (4 connections) — `src/io/MidiAcia.hpp`
- *... and 57 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (21 shared connections)
- [Community 7](Community_7.md) (20 shared connections)
- [Community 621](Community_621.md) (10 shared connections)
- [Community 13](Community_13.md) (10 shared connections)
- [Community 467](Community_467.md) (8 shared connections)
- [Community 20](Community_20.md) (6 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 460](Community_460.md) (4 shared connections)
- [Community 352](Community_352.md) (4 shared connections)
- [Community 19](Community_19.md) (4 shared connections)
- [Community 24](Community_24.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Scheduler.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 135 (49%)
- INFERRED: 141 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*