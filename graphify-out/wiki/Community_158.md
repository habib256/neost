# Community 158

> 134 nodes

## Key Concepts

- **.write8()** (92 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_written_marks_logic.cpp`
- **Rig** (22 connections) — `tests/stx_data_crc_write_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (21 connections) — `tests/fdc_mount_guard_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.data()** (6 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.finish()** (6 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_written_marks_logic.cpp`
- **.command()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.dma()** (5 connections) — `tests/fdc_written_marks_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- *... and 109 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (28 shared connections)
- [Community 593](Community_593.md) (16 shared connections)
- [Community 505](Community_505.md) (11 shared connections)
- [Community 438](Community_438.md) (10 shared connections)
- [Community 531](Community_531.md) (10 shared connections)
- [Community 899](Community_899.md) (5 shared connections)
- [Community 410](Community_410.md) (5 shared connections)
- [Community 419](Community_419.md) (5 shared connections)
- [Community 447](Community_447.md) (5 shared connections)
- [Community 355](Community_355.md) (5 shared connections)
- [Community 185](Community_185.md) (5 shared connections)
- [Community 363](Community_363.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/core/Cpu68k.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_written_marks_logic.cpp`
- `tests/stx_data_crc_write_logic.cpp`

## Audit Trail

- EXTRACTED: 190 (50%)
- INFERRED: 187 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*