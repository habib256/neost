# Community 100

> 103 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (27 connections) — `tests/stx_deleted_track_logic.cpp`
- **Rig** (26 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (6 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/stx_deleted_track_logic.cpp`
- **.reg()** (6 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.read()** (5 connections) — `tests/stx_deleted_track_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/stx_deleted_track_logic.cpp`
- **.mode()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.data()** (4 connections) — `tests/stx_deleted_track_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.armIndex()** (4 connections) — `tests/stx_deleted_track_logic.cpp`
- *... and 78 more nodes in this community*

## Relationships

- [Community 472](Community_472.md) (23 shared connections)
- [Community 12](Community_12.md) (16 shared connections)
- [Community 499](Community_499.md) (10 shared connections)
- [Community 481](Community_481.md) (9 shared connections)
- [Community 405](Community_405.md) (7 shared connections)
- [Community 140](Community_140.md) (6 shared connections)
- [Community 558](Community_558.md) (5 shared connections)
- [Community 354](Community_354.md) (5 shared connections)
- [Community 353](Community_353.md) (5 shared connections)
- [Community 197](Community_197.md) (5 shared connections)
- [Community 142](Community_142.md) (5 shared connections)
- [Community 242](Community_242.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/stx_deleted_track_logic.cpp`

## Audit Trail

- EXTRACTED: 145 (44%)
- INFERRED: 188 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*