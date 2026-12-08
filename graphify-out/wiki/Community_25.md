# Community 25

> 94 nodes

## Key Concepts

- **MidiAcia** (57 connections) — `src/io/MidiAcia.hpp`
- **.hardReset()** (55 connections) — `src/core/Machine.hpp`
- **MidiAcia.cpp** (21 connections) — `src/io/MidiAcia.cpp`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (11 connections) — `docs/IMPLEMENTED.md`
- **.reset()** (10 connections) — `src/io/MidiAcia.hpp`
- **.serialize()** (10 connections) — `src/io/MidiAcia.hpp`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia::onRxPace()** (7 connections) — `src/io/MidiAcia.cpp`
- **.setMidiSinkTimed()** (7 connections) — `src/io/MidiAcia.hpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **** (5 connections) — `src/io/MidiAcia.cpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **App::midiRingApply()** (5 connections) — `src/gui/App.cpp`
- **MidiAcia::armRxPace()** (5 connections) — `src/io/MidiAcia.cpp`
- **.setScheduler()** (5 connections) — `src/io/MidiAcia.hpp`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 69 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (18 shared connections)
- [Community 248](Community_248.md) (16 shared connections)
- [Community 7](Community_7.md) (13 shared connections)
- [Community 327](Community_327.md) (7 shared connections)
- [Community 653](Community_653.md) (6 shared connections)
- [Community 127](Community_127.md) (5 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 79](Community_79.md) (4 shared connections)
- [Community 23](Community_23.md) (4 shared connections)
- [Community 214](Community_214.md) (4 shared connections)
- [Community 26](Community_26.md) (3 shared connections)
- [Community 10](Community_10.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Crossbar.hpp`
- `src/core/Machine.hpp`
- `src/gui/App.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 148 (49%)
- INFERRED: 153 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*