# Community 100

> 79 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (27 connections) — `tests/stx_deleted_track_logic.cpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.refreshDriveSide()** (6 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/stx_deleted_track_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/stx_deleted_track_logic.cpp`
- **.setDriveEnabled()** (5 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.transitionForceWprt()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.mode()** (4 connections) — `tests/stx_deleted_track_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.data()** (4 connections) — `tests/stx_deleted_track_logic.cpp`
- **.armIndex()** (4 connections) — `tests/stx_deleted_track_logic.cpp`
- **1. Bus & mémoire (ioMem.c, cpu/memory.c, stMemory.c)** (4 connections) — `docs/HATARI_MAPPING.md`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.mode()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.data()** (3 connections) — `tests/fdc_register_logic.cpp`
- *... and 54 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (17 shared connections)
- [Community 174](Community_174.md) (13 shared connections)
- [Community 472](Community_472.md) (10 shared connections)
- [Community 451](Community_451.md) (7 shared connections)
- [Community 596](Community_596.md) (7 shared connections)
- [Community 273](Community_273.md) (5 shared connections)
- [Community 474](Community_474.md) (5 shared connections)
- [Community 321](Community_321.md) (5 shared connections)
- [Community 241](Community_241.md) (5 shared connections)
- [Community 197](Community_197.md) (5 shared connections)
- [Community 142](Community_142.md) (5 shared connections)
- [Community 293](Community_293.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/io/Fdc.hpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`
- `tests/stx_deleted_track_logic.cpp`

## Audit Trail

- EXTRACTED: 111 (38%)
- INFERRED: 183 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*