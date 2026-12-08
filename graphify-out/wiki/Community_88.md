# Community 88

> 101 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (26 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.readReg()** (4 connections) — `src/io/Ncr5380.hpp`
- **.mode()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_transfer_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.armIndex()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **1. Bus & mémoire (ioMem.c, cpu/memory.c, stMemory.c)** (4 connections) — `docs/HATARI_MAPPING.md`
- *... and 76 more nodes in this community*

## Relationships

- [Community 627](Community_627.md) (23 shared connections)
- [Community 12](Community_12.md) (22 shared connections)
- [Community 464](Community_464.md) (12 shared connections)
- [Community 194](Community_194.md) (5 shared connections)
- [Community 125](Community_125.md) (5 shared connections)
- [Community 233](Community_233.md) (5 shared connections)
- [Community 178](Community_178.md) (5 shared connections)
- [Community 136](Community_136.md) (5 shared connections)
- [Community 206](Community_206.md) (5 shared connections)
- [Community 123](Community_123.md) (5 shared connections)
- [Community 151](Community_151.md) (5 shared connections)
- [Community 181](Community_181.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 140 (43%)
- INFERRED: 184 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*