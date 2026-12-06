# Community 25

> 78 nodes

## Key Concepts

- **MidiAcia** (62 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia.cpp** (21 connections) — `src/io/MidiAcia.cpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (12 connections) — `src/io/MidiAcia.hpp`
- **.serialize()** (11 connections) — `src/io/MidiAcia.hpp`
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
- **.read8()** (5 connections) — `src/io/MidiAcia.hpp`
- **App::midiRingApply()** (5 connections) — `src/gui/App.cpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mfp** (4 connections) — `src/io/MidiAcia.hpp`
- **.peripheralReset()** (4 connections) — `src/core/Bus.hpp`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- **.txData()** (4 connections) — `src/io/MidiAcia.hpp`
- **.setAciaLineMidi()** (4 connections) — `src/io/Mfp.hpp`
- **MidiAcia::onTxEmpty()** (4 connections) — `src/io/MidiAcia.cpp`
- **.setMidiSink()** (4 connections) — `src/io/MidiAcia.hpp`
- *... and 53 more nodes in this community*

## Relationships

- [Community 88](Community_88.md) (12 shared connections)
- [Community 7](Community_7.md) (8 shared connections)
- [Community 452](Community_452.md) (7 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 39](Community_39.md) (7 shared connections)
- [Community 130](Community_130.md) (5 shared connections)
- [Community 129](Community_129.md) (4 shared connections)
- [Community 234](Community_234.md) (4 shared connections)
- [Community 214](Community_214.md) (3 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 116](Community_116.md) (3 shared connections)
- [Community 34](Community_34.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/gui/App.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 124 (60%)
- INFERRED: 82 (40%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*