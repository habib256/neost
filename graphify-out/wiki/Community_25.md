# Community 25

> 73 nodes

## Key Concepts

- **MidiAcia** (57 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia.cpp** (21 connections) — `src/io/MidiAcia.cpp`
- **.resetHw()** (13 connections) — `src/io/Ikbd.hpp`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (10 connections) — `src/io/MidiAcia.hpp`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **MidiAcia::onRxPace()** (7 connections) — `src/io/MidiAcia.cpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **** (5 connections) — `src/io/MidiAcia.cpp`
- **.rdIkbd()** (5 connections) — `src/core/Bus.hpp`
- **.rdMidi()** (5 connections) — `src/core/Bus.hpp`
- **.wrIkbd()** (5 connections) — `src/core/Bus.hpp`
- **.wrMidi()** (5 connections) — `src/core/Bus.hpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia::armRxPace()** (5 connections) — `src/io/MidiAcia.cpp`
- **.setScheduler()** (5 connections) — `src/io/MidiAcia.hpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- **.txData()** (4 connections) — `src/io/MidiAcia.hpp`
- *... and 48 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (22 shared connections)
- [Community 405](Community_405.md) (12 shared connections)
- [Community 9](Community_9.md) (9 shared connections)
- [Community 230](Community_230.md) (5 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 65](Community_65.md) (4 shared connections)
- [Community 373](Community_373.md) (4 shared connections)
- [Community 592](Community_592.md) (4 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 195](Community_195.md) (3 shared connections)
- [Community 541](Community_541.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/audio/MidiOutHost.hpp`
- `src/core/Bus.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 117 (55%)
- INFERRED: 95 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*