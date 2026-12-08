# Community 88

> 90 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **Rig** (23 connections) — `tests/ipf_image_logic.cpp`
- **FdcRig** (22 connections) — `tests/fuzz_diskimage.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.reg()** (7 connections) — `tests/ipf_image_logic.cpp`
- **.dma()** (7 connections) — `tests/ipf_image_logic.cpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.mode()** (6 connections) — `tests/ipf_image_logic.cpp`
- **.data()** (6 connections) — `tests/ipf_image_logic.cpp`
- **.data()** (6 connections) — `tests/fuzz_diskimage.cpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/fuzz_diskimage.cpp`
- **.writeSector()** (5 connections) — `tests/ipf_image_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.reg()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.readSector()** (4 connections) — `tests/ipf_image_logic.cpp`
- **.dma()** (4 connections) — `tests/fuzz_diskimage.cpp`
- *... and 65 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (18 shared connections)
- [Community 627](Community_627.md) (10 shared connections)
- [Community 44](Community_44.md) (10 shared connections)
- [Community 39](Community_39.md) (9 shared connections)
- [Community 243](Community_243.md) (8 shared connections)
- [Community 321](Community_321.md) (5 shared connections)
- [Community 235](Community_235.md) (5 shared connections)
- [Community 200](Community_200.md) (5 shared connections)
- [Community 241](Community_241.md) (5 shared connections)
- [Community 176](Community_176.md) (5 shared connections)
- [Community 168](Community_168.md) (5 shared connections)
- [Community 233](Community_233.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/core/Cpu68k.hpp`
- `src/io/Fdc.hpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`
- `tests/fuzz_diskimage.cpp`
- `tests/ipf_image_logic.cpp`

## Audit Trail

- EXTRACTED: 143 (45%)
- INFERRED: 176 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*