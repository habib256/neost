# Community 25

> 60 nodes

## Key Concepts

- **MidiAcia** (63 connections) — `src/io/MidiAcia.hpp`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (12 connections) — `src/io/MidiAcia.hpp`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia::onRxPace()** (7 connections) — `src/io/MidiAcia.cpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **.setScheduler()** (5 connections) — `src/io/MidiAcia.hpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mfp** (4 connections) — `src/io/MidiAcia.hpp`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- **.txData()** (4 connections) — `src/io/MidiAcia.hpp`
- **.setAciaLineMidi()** (4 connections) — `src/io/Mfp.hpp`
- **MidiAcia::onTxEmpty()** (4 connections) — `src/io/MidiAcia.cpp`
- **MIDI — NeoST choisit son appareil, dans les deux sens (2026-08-29)** (4 connections) — `CHANGELOG.md`
- **.armRxPace()** (3 connections) — `src/io/MidiAcia.hpp`
- **.armTx()** (3 connections) — `src/io/MidiAcia.hpp`
- **.pushRx()** (3 connections) — `src/io/MidiAcia.hpp`
- **.receiveExternal()** (3 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (3 connections) — `src/io/MidiAcia.hpp`
- **.destinations()** (3 connections) — `src/audio/MidiOutHost.hpp`
- **Audit Hatari, 6ᵉ passe : chasse avant release (2026-07-12)** (3 connections) — `CHANGELOG.md`
- *... and 35 more nodes in this community*

## Relationships

- [Community 150](Community_150.md) (14 shared connections)
- [Community 6](Community_6.md) (8 shared connections)
- [Community 79](Community_79.md) (6 shared connections)
- [Community 24](Community_24.md) (6 shared connections)
- [Community 70](Community_70.md) (5 shared connections)
- [Community 611](Community_611.md) (5 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 696](Community_696.md) (4 shared connections)
- [Community 7](Community_7.md) (4 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 405](Community_405.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/audio/MidiOutHost.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 100 (64%)
- INFERRED: 56 (36%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*