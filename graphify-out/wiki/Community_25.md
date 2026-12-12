# Community 25

> 76 nodes

## Key Concepts

- **MidiAcia** (63 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia.cpp** (21 connections) — `src/io/MidiAcia.cpp`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (12 connections) — `src/io/MidiAcia.hpp`
- **7. IKBD / ACIA / MIDI (acia.c, ikbd.c, midi.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia::onRxPace()** (7 connections) — `src/io/MidiAcia.cpp`
- **.setMidiSinkTimed()** (7 connections) — `src/io/MidiAcia.hpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **.rdMidi()** (5 connections) — `src/core/Bus.hpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **App::midiRingApply()** (5 connections) — `src/gui/App.cpp`
- **.setScheduler()** (5 connections) — `src/io/MidiAcia.hpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mfp** (4 connections) — `src/io/MidiAcia.hpp`
- **.peripheralReset()** (4 connections) — `src/core/Bus.hpp`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- **.txData()** (4 connections) — `src/io/MidiAcia.hpp`
- **.setAciaLineMidi()** (4 connections) — `src/io/Mfp.hpp`
- **MidiAcia::onTxEmpty()** (4 connections) — `src/io/MidiAcia.cpp`
- *... and 51 more nodes in this community*

## Relationships

- [Community 197](Community_197.md) (15 shared connections)
- [Community 7](Community_7.md) (8 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 475](Community_475.md) (5 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 37](Community_37.md) (5 shared connections)
- [Community 46](Community_46.md) (5 shared connections)
- [Community 558](Community_558.md) (5 shared connections)
- [Community 573](Community_573.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 54](Community_54.md) (3 shared connections)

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

- EXTRACTED: 124 (59%)
- INFERRED: 85 (41%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*