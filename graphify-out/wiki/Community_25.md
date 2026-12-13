# Community 25

> 93 nodes

## Key Concepts

- **MidiAcia** (63 connections) — `src/io/MidiAcia.hpp`
- **.hardReset()** (59 connections) — `src/core/Machine.hpp`
- **.reconfigure()** (54 connections) — `src/core/Machine.hpp`
- **.reset()** (53 connections) — `src/core/Machine.hpp`
- **MidiAcia.cpp** (21 connections) — `src/io/MidiAcia.cpp`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (12 connections) — `src/io/MidiAcia.hpp`
- **.resetHw()** (11 connections) — `src/io/Ikbd.hpp`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **.abortParked_()** (10 connections) — `src/core/Machine.hpp`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (10 connections) — `docs/IMPLEMENTED.md`
- **Passes d'audit et chasses aux bugs** (10 connections) — `docs/IMPLEMENTED.md`
- **.setMegaSteSpeed()** (9 connections) — `src/core/Cpu68k.hpp`
- **.reset()** (9 connections) — `src/core/DmaSound.hpp`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **App::midiInApply()** (7 connections) — `src/gui/App.cpp`
- **testBlitterResetRetention()** (7 connections) — `tests/blitter_reset_retention_logic.cpp`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **.megaSteReset()** (6 connections) — `src/core/Bus.hpp`
- *... and 68 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (36 shared connections)
- [Community 87](Community_87.md) (22 shared connections)
- [Community 10](Community_10.md) (20 shared connections)
- [Community 14](Community_14.md) (12 shared connections)
- [Community 699](Community_699.md) (12 shared connections)
- [Community 7](Community_7.md) (11 shared connections)
- [Community 214](Community_214.md) (9 shared connections)
- [Community 27](Community_27.md) (9 shared connections)
- [Community 475](Community_475.md) (7 shared connections)
- [Community 49](Community_49.md) (7 shared connections)
- [Community 292](Community_292.md) (6 shared connections)
- [Community 85](Community_85.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/gui/App.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`
- `tests/blitter_reset_retention_logic.cpp`

## Audit Trail

- EXTRACTED: 182 (41%)
- INFERRED: 266 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*