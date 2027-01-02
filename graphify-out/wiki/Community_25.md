# Community 25

> 77 nodes

## Key Concepts

- **MidiAcia** (60 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia.cpp** (26 connections) — `src/io/MidiAcia.cpp`
- **.write8()** (13 connections) — `src/io/MidiAcia.hpp`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **ACIA, IKBD et MIDI — écarts voulus (ne pas réaligner)** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.reset()** (10 connections) — `src/io/MidiAcia.hpp`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (7 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia::onRxPace()** (7 connections) — `src/io/MidiAcia.cpp`
- **.setMidiSinkTimed()** (7 connections) — `src/io/MidiAcia.hpp`
- **** (6 connections) — `src/io/MidiAcia.cpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txData()** (6 connections) — `src/io/MidiAcia.hpp`
- **sevenBits()** (6 connections) — `src/io/MidiAcia.cpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **.pushRx()** (5 connections) — `src/io/MidiAcia.hpp`
- **App::midiRingApply()** (5 connections) — `src/gui/App.cpp`
- **.setScheduler()** (5 connections) — `src/io/MidiAcia.hpp`
- **receivedParityWrong()** (5 connections) — `src/io/MidiAcia.cpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- **.setAciaLineMidi()** (4 connections) — `src/io/Mfp.hpp`
- **MidiAcia::onTxEmpty()** (4 connections) — `src/io/MidiAcia.cpp`
- *... and 52 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (19 shared connections)
- [Community 505](Community_505.md) (6 shared connections)
- [Community 7](Community_7.md) (6 shared connections)
- [Community 52](Community_52.md) (5 shared connections)
- [Community 727](Community_727.md) (4 shared connections)
- [Community 292](Community_292.md) (4 shared connections)
- [Community 541](Community_541.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 23](Community_23.md) (2 shared connections)
- [Community 40](Community_40.md) (2 shared connections)
- [Community 67](Community_67.md) (2 shared connections)
- [Community 428](Community_428.md) (2 shared connections)

## Source Files

- `docs/EXTENSIONS.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/archive/CHANGELOG_0.5_et_avant.md`
- `docs/archive/CHANGELOG_0.6.md`
- `src/gui/App.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 128 (64%)
- INFERRED: 73 (36%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*