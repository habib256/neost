# Community 25

> 87 nodes

## Key Concepts

- **MidiAcia** (63 connections) — `src/io/MidiAcia.hpp`
- **MidiAcia.cpp** (21 connections) — `src/io/MidiAcia.cpp`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (12 connections) — `src/io/MidiAcia.hpp`
- **.serialize()** (12 connections) — `src/io/MidiAcia.hpp`
- **Les extensions, une par une** (10 connections) — `docs/EXTENSIONS.md`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **Périphériques des ports — un par port : clés joystick / série, DAC Pro Sound, boutons (`--plug`, GUI Dongles)** (8 connections) — `docs/EXTENSIONS.md`
- **Cœur & boot** (7 connections) — `docs/IMPLEMENTED.md`
- **.emitTx()** (6 connections) — `src/io/MidiAcia.hpp`
- **.raiseIfReady()** (6 connections) — `src/io/MidiAcia.hpp`
- **.read8()** (6 connections) — `src/io/MidiAcia.hpp`
- **.txBitCycles()** (6 connections) — `src/io/MidiAcia.hpp`
- **.setGpipReadHook()** (6 connections) — `src/io/Mfp.hpp`
- **.nextTxEdge()** (5 connections) — `src/io/MidiAcia.hpp`
- **.setScheduler()** (5 connections) — `src/io/MidiAcia.hpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mfp** (4 connections) — `src/io/MidiAcia.hpp`
- **.disassemble()** (4 connections) — `extern/moira/Moira/Moira.h`
- **.armRxPace()** (4 connections) — `src/io/MidiAcia.hpp`
- **.txData()** (4 connections) — `src/io/MidiAcia.hpp`
- **.setAciaLineMidi()** (4 connections) — `src/io/Mfp.hpp`
- *... and 62 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (25 shared connections)
- [Community 24](Community_24.md) (11 shared connections)
- [Community 405](Community_405.md) (5 shared connections)
- [Community 472](Community_472.md) (5 shared connections)
- [Community 51](Community_51.md) (5 shared connections)
- [Community 451](Community_451.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 757](Community_757.md) (3 shared connections)
- [Community 195](Community_195.md) (3 shared connections)
- [Community 71](Community_71.md) (3 shared connections)
- [Community 165](Community_165.md) (3 shared connections)
- [Community 292](Community_292.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `extern/moira/Moira/Moira.h`
- `src/core/Cpu68k.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 147 (60%)
- INFERRED: 98 (40%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*