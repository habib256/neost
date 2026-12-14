# Community 25

> 70 nodes

## Key Concepts

- **MidiAcia** (63 connections) — `src/io/MidiAcia.hpp`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (12 connections) — `src/io/MidiAcia.hpp`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia::onRxPace()** (7 connections) — `src/io/MidiAcia.cpp`
- **.setMidiSinkTimed()** (7 connections) — `src/io/MidiAcia.hpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **App::midiRingApply()** (5 connections) — `src/gui/App.cpp`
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

- [Community 319](Community_319.md) (13 shared connections)
- [Community 24](Community_24.md) (8 shared connections)
- [Community 6](Community_6.md) (8 shared connections)
- [Community 7](Community_7.md) (8 shared connections)
- [Community 95](Community_95.md) (6 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 405](Community_405.md) (4 shared connections)
- [Community 451](Community_451.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 79](Community_79.md) (3 shared connections)
- [Community 220](Community_220.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/audio/MidiOutHost.hpp`
- `src/gui/App.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 109 (59%)
- INFERRED: 77 (41%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*