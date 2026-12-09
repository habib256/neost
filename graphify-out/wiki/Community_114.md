# Community 114

> 116 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (27 connections) — `tests/stx_deleted_track_logic.cpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.refreshDriveSide()** (6 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/stx_deleted_track_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/stx_deleted_track_logic.cpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.mode()** (4 connections) — `tests/stx_deleted_track_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.data()** (4 connections) — `tests/stx_deleted_track_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- **.armIndex()** (4 connections) — `tests/stx_deleted_track_logic.cpp`
- *... and 91 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (21 shared connections)
- [Community 18](Community_18.md) (14 shared connections)
- [Community 653](Community_653.md) (11 shared connections)
- [Community 113](Community_113.md) (6 shared connections)
- [Community 23](Community_23.md) (5 shared connections)
- [Community 79](Community_79.md) (5 shared connections)
- [Community 228](Community_228.md) (5 shared connections)
- [Community 264](Community_264.md) (5 shared connections)
- [Community 273](Community_273.md) (5 shared connections)
- [Community 157](Community_157.md) (5 shared connections)
- [Community 128](Community_128.md) (5 shared connections)
- [Community 172](Community_172.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/io/Fdc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`
- `tests/stx_deleted_track_logic.cpp`

## Audit Trail

- EXTRACTED: 159 (47%)
- INFERRED: 182 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*