# Community 25

> 70 nodes

## Key Concepts

- **MidiAcia** (63 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia.cpp** (21 connections) — `src/io/MidiAcia.cpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (12 connections) — `src/io/MidiAcia.hpp`
- **.serialize()** (12 connections) — `src/io/MidiAcia.hpp`
- **7. IKBD / ACIA / MIDI (acia.c, ikbd.c, midi.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia::onRxPace()** (7 connections) — `src/io/MidiAcia.cpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **.setScheduler()** (5 connections) — `src/io/MidiAcia.hpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mfp** (4 connections) — `src/io/MidiAcia.hpp`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- **.txData()** (4 connections) — `src/io/MidiAcia.hpp`
- **.setAciaLineMidi()** (4 connections) — `src/io/Mfp.hpp`
- **MidiAcia::onTxEmpty()** (4 connections) — `src/io/MidiAcia.cpp`
- **.setMidiSink()** (4 connections) — `src/io/MidiAcia.hpp`
- **.warmReset()** (4 connections) — `src/io/MidiAcia.hpp`
- **MIDI — NeoST choisit son appareil, dans les deux sens (2026-08-29)** (4 connections) — `CHANGELOG.md`
- **.armRxPace()** (3 connections) — `src/io/MidiAcia.hpp`
- *... and 45 more nodes in this community*

## Relationships

- [Community 467](Community_467.md) (16 shared connections)
- [Community 7](Community_7.md) (8 shared connections)
- [Community 245](Community_245.md) (5 shared connections)
- [Community 1](Community_1.md) (5 shared connections)
- [Community 102](Community_102.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 327](Community_327.md) (5 shared connections)
- [Community 460](Community_460.md) (3 shared connections)
- [Community 621](Community_621.md) (3 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/audio/MidiOutHost.hpp`
- `src/core/DmaSound.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 116 (61%)
- INFERRED: 75 (39%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*