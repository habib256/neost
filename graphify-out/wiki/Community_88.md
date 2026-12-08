# Community 88

> 114 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_written_marks_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (22 connections) — `tests/stx_data_crc_write_logic.cpp`
- **Rig** (21 connections) — `tests/fdc_mount_guard_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_written_marks_logic.cpp`
- **.command()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.data()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.dma()** (5 connections) — `tests/fdc_written_marks_logic.cpp`
- **.cmd()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/stx_data_crc_write_logic.cpp`
- *... and 89 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (33 shared connections)
- [Community 627](Community_627.md) (12 shared connections)
- [Community 653](Community_653.md) (12 shared connections)
- [Community 321](Community_321.md) (6 shared connections)
- [Community 139](Community_139.md) (5 shared connections)
- [Community 287](Community_287.md) (5 shared connections)
- [Community 101](Community_101.md) (5 shared connections)
- [Community 125](Community_125.md) (5 shared connections)
- [Community 233](Community_233.md) (5 shared connections)
- [Community 215](Community_215.md) (5 shared connections)
- [Community 191](Community_191.md) (5 shared connections)
- [Community 206](Community_206.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/io/Fdc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_written_marks_logic.cpp`
- `tests/stx_data_crc_write_logic.cpp`

## Audit Trail

- EXTRACTED: 166 (47%)
- INFERRED: 188 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*