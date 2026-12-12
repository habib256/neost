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
- **.setMidiSinkTimed()** (7 connections) — `src/io/MidiAcia.hpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **DmaSound::catchUpMicrowire()** (6 connections) — `src/core/DmaSound.cpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia::armRxPace()** (5 connections) — `src/io/MidiAcia.cpp`
- **.setScheduler()** (5 connections) — `src/io/MidiAcia.hpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mfp** (4 connections) — `src/io/MidiAcia.hpp`
- **.peripheralReset()** (4 connections) — `src/core/Bus.hpp`
- *... and 57 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (25 shared connections)
- [Community 7](Community_7.md) (19 shared connections)
- [Community 20](Community_20.md) (13 shared connections)
- [Community 481](Community_481.md) (8 shared connections)
- [Community 13](Community_13.md) (7 shared connections)
- [Community 467](Community_467.md) (6 shared connections)
- [Community 194](Community_194.md) (6 shared connections)
- [Community 475](Community_475.md) (5 shared connections)
- [Community 64](Community_64.md) (4 shared connections)
- [Community 292](Community_292.md) (4 shared connections)
- [Community 85](Community_85.md) (4 shared connections)
- [Community 91](Community_91.md) (3 shared connections)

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
- `src/io/FalconIde.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 133 (48%)
- INFERRED: 143 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*