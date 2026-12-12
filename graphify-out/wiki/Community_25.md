# Community 25

> 72 nodes

## Key Concepts

- **MidiAcia** (62 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia.cpp** (21 connections) — `src/io/MidiAcia.cpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (12 connections) — `src/io/MidiAcia.hpp`
- **.setRxSource()** (11 connections) — `src/io/MidiAcia.hpp`
- **7. IKBD / ACIA / MIDI (acia.c, ikbd.c, midi.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **.rdMidi()** (5 connections) — `src/core/Bus.hpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (5 connections) — `src/io/MidiAcia.hpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mfp** (4 connections) — `src/io/MidiAcia.hpp`
- **.peripheralReset()** (4 connections) — `src/core/Bus.hpp`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- **.txData()** (4 connections) — `src/io/MidiAcia.hpp`
- **.setAciaLineMidi()** (4 connections) — `src/io/Mfp.hpp`
- **MidiAcia::onTxEmpty()** (4 connections) — `src/io/MidiAcia.cpp`
- **.setMidiSink()** (4 connections) — `src/io/MidiAcia.hpp`
- **.warmReset()** (4 connections) — `src/io/MidiAcia.hpp`
- **.armRxPace()** (3 connections) — `src/io/MidiAcia.hpp`
- **.armTx()** (3 connections) — `src/io/MidiAcia.hpp`
- *... and 47 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (20 shared connections)
- [Community 7](Community_7.md) (8 shared connections)
- [Community 475](Community_475.md) (5 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 70](Community_70.md) (5 shared connections)
- [Community 32](Community_32.md) (4 shared connections)
- [Community 467](Community_467.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 499](Community_499.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 136](Community_136.md) (2 shared connections)
- [Community 142](Community_142.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 120 (62%)
- INFERRED: 72 (38%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*