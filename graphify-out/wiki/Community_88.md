# Community 88

> 108 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **FdcRig** (22 connections) — `tests/fuzz_diskimage.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.data()** (6 connections) — `tests/fuzz_diskimage.cpp`
- **.mode()** (5 connections) — `tests/fuzz_diskimage.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.reg()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.dma()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.cmd()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.mode()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- **.setDriveEnabled()** (4 connections) — `src/io/Fdc.hpp`
- *... and 83 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (16 shared connections)
- [Community 82](Community_82.md) (13 shared connections)
- [Community 327](Community_327.md) (12 shared connections)
- [Community 653](Community_653.md) (9 shared connections)
- [Community 39](Community_39.md) (7 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 275](Community_275.md) (5 shared connections)
- [Community 200](Community_200.md) (5 shared connections)
- [Community 125](Community_125.md) (5 shared connections)
- [Community 233](Community_233.md) (5 shared connections)
- [Community 191](Community_191.md) (5 shared connections)
- [Community 206](Community_206.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`
- `tests/fuzz_diskimage.cpp`

## Audit Trail

- EXTRACTED: 152 (47%)
- INFERRED: 174 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*