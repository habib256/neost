# Community 25

> 64 nodes

## Key Concepts

- **MidiAcia** (57 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia.cpp** (21 connections) — `src/io/MidiAcia.cpp`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **App::midiInApply()** (7 connections) — `src/gui/App.cpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **** (5 connections) — `src/io/MidiAcia.cpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **.setScheduler()** (5 connections) — `src/io/MidiAcia.hpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- **.txData()** (4 connections) — `src/io/MidiAcia.hpp`
- **.destinations()** (4 connections) — `src/audio/MidiOutHost.hpp`
- **MidiAcia::onTxEmpty()** (4 connections) — `src/io/MidiAcia.cpp`
- **.setMidiSink()** (4 connections) — `src/io/MidiAcia.hpp`
- **.warmReset()** (4 connections) — `src/io/MidiAcia.hpp`
- **MIDI — NeoST choisit son appareil, dans les deux sens (2026-08-29)** (4 connections) — `CHANGELOG.md`
- **Mfp** (3 connections) — `src/io/MidiAcia.hpp`
- **.resetHw()** (3 connections) — `src/io/Ikbd.hpp`
- **.armTx()** (3 connections) — `src/io/MidiAcia.hpp`
- *... and 39 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (21 shared connections)
- [Community 653](Community_653.md) (9 shared connections)
- [Community 553](Community_553.md) (5 shared connections)
- [Community 243](Community_243.md) (4 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 100](Community_100.md) (3 shared connections)
- [Community 627](Community_627.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 42](Community_42.md) (2 shared connections)
- [Community 542](Community_542.md) (2 shared connections)
- [Community 304](Community_304.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/audio/MidiOutHost.hpp`
- `src/gui/App.cpp`
- `src/io/Ikbd.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 105 (61%)
- INFERRED: 66 (39%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*