# Community 114

> 93 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (26 connections) — `tests/fdc_media_change_logic.cpp`
- **FdcRig** (22 connections) — `tests/fuzz_diskimage.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.data()** (6 connections) — `tests/fuzz_diskimage.cpp`
- **.reg()** (6 connections) — `tests/fdc_media_change_logic.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.mode()** (5 connections) — `tests/fuzz_diskimage.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_media_change_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.reg()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.dma()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.cmd()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.mode()** (4 connections) — `tests/fdc_media_change_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_media_change_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.armIndex()** (4 connections) — `tests/fdc_media_change_logic.cpp`
- *... and 68 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (22 shared connections)
- [Community 653](Community_653.md) (12 shared connections)
- [Community 467](Community_467.md) (10 shared connections)
- [Community 38](Community_38.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 23](Community_23.md) (5 shared connections)
- [Community 79](Community_79.md) (5 shared connections)
- [Community 191](Community_191.md) (5 shared connections)
- [Community 228](Community_228.md) (5 shared connections)
- [Community 314](Community_314.md) (5 shared connections)
- [Community 264](Community_264.md) (5 shared connections)
- [Community 168](Community_168.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fuzz_diskimage.cpp`

## Audit Trail

- EXTRACTED: 137 (43%)
- INFERRED: 182 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*