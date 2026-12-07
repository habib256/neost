# Community 25

> 71 nodes

## Key Concepts

- **MidiAcia** (62 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (12 connections) — `src/io/MidiAcia.hpp`
- **7. IKBD / ACIA / MIDI (acia.c, ikbd.c, midi.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.setRxSource()** (10 connections) — `src/io/MidiAcia.hpp`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia::onRxPace()** (7 connections) — `src/io/MidiAcia.cpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **.setMidiSinkTimed()** (6 connections) — `src/io/MidiAcia.hpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mfp** (4 connections) — `src/io/MidiAcia.hpp`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- **.txData()** (4 connections) — `src/io/MidiAcia.hpp`
- **.setAciaLineMidi()** (4 connections) — `src/io/Mfp.hpp`
- **MidiAcia::onTxEmpty()** (4 connections) — `src/io/MidiAcia.cpp`
- **.setMidiSink()** (4 connections) — `src/io/MidiAcia.hpp`
- **.warmReset()** (4 connections) — `src/io/MidiAcia.hpp`
- **.armRxPace()** (3 connections) — `src/io/MidiAcia.hpp`
- **.armTx()** (3 connections) — `src/io/MidiAcia.hpp`
- **.pushRx()** (3 connections) — `src/io/MidiAcia.hpp`
- **.receiveExternal()** (3 connections) — `src/io/MidiAcia.hpp`
- *... and 46 more nodes in this community*

## Relationships

- [Community 359](Community_359.md) (16 shared connections)
- [Community 7](Community_7.md) (9 shared connections)
- [Community 176](Community_176.md) (6 shared connections)
- [Community 88](Community_88.md) (5 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 23](Community_23.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 214](Community_214.md) (3 shared connections)
- [Community 116](Community_116.md) (3 shared connections)
- [Community 160](Community_160.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/core/DmaSound.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 109 (60%)
- INFERRED: 72 (40%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*