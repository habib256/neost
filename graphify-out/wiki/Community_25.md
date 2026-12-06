# Community 25

> 81 nodes

## Key Concepts

- **MidiAcia** (62 connections) — `src/io/MidiAcia.hpp`
- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **MidiAcia.cpp** (21 connections) — `src/io/MidiAcia.cpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (12 connections) — `src/io/MidiAcia.hpp`
- **.serialize()** (11 connections) — `src/io/MidiAcia.hpp`
- **7. IKBD / ACIA / MIDI (acia.c, ikbd.c, midi.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.setRxSource()** (10 connections) — `src/io/MidiAcia.hpp`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.advanceMicrowire()** (7 connections) — `src/core/DmaSound.hpp`
- **MidiAcia::onRxPace()** (7 connections) — `src/io/MidiAcia.cpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **DmaSound::armFrameEnd()** (6 connections) — `src/core/DmaSound.cpp`
- **DmaSound::catchUpMicrowire()** (6 connections) — `src/core/DmaSound.cpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (5 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia::armRxPace()** (5 connections) — `src/io/MidiAcia.cpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mfp** (4 connections) — `src/io/MidiAcia.hpp`
- **.peripheralReset()** (4 connections) — `src/core/Bus.hpp`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- *... and 56 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (27 shared connections)
- [Community 7](Community_7.md) (20 shared connections)
- [Community 142](Community_142.md) (16 shared connections)
- [Community 452](Community_452.md) (5 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 234](Community_234.md) (5 shared connections)
- [Community 54](Community_54.md) (4 shared connections)
- [Community 85](Community_85.md) (4 shared connections)
- [Community 19](Community_19.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 228](Community_228.md) (3 shared connections)
- [Community 214](Community_214.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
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

- EXTRACTED: 135 (50%)
- INFERRED: 134 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*