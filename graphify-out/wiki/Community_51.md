# Community 51

> 37 nodes

## Key Concepts

- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.refreshDriveSide()** (6 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.applyFastFdc()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.fdcClearIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- **.mode()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.data()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.address()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.command()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.busy()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **cmdType()** (3 connections) — `src/io/Fdc.cpp`
- **.indexState()** (2 connections) — `src/io/Fdc.hpp`
- *... and 12 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (20 shared connections)
- [Community 127](Community_127.md) (11 shared connections)
- [Community 37](Community_37.md) (10 shared connections)
- [Community 91](Community_91.md) (9 shared connections)
- [Community 296](Community_296.md) (6 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 593](Community_593.md) (3 shared connections)
- [Community 764](Community_764.md) (3 shared connections)
- [Community 292](Community_292.md) (2 shared connections)
- [Community 471](Community_471.md) (2 shared connections)
- [Community 140](Community_140.md) (2 shared connections)
- [Community 464](Community_464.md) (2 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Scc.hpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 61 (35%)
- INFERRED: 111 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*