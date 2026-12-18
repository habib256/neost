# Community 206

> 93 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (27 connections) — `tests/stx_absent_track_logic.cpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **.reg()** (8 connections) — `tests/stx_absent_track_logic.cpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.dma()** (7 connections) — `tests/stx_absent_track_logic.cpp`
- **.finish()** (7 connections) — `tests/stx_absent_track_logic.cpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.mode()** (6 connections) — `tests/stx_absent_track_logic.cpp`
- **.data()** (6 connections) — `tests/stx_absent_track_logic.cpp`
- **.writeTrack()** (6 connections) — `tests/stx_absent_track_logic.cpp`
- **.writeSector()** (6 connections) — `tests/stx_absent_track_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.mode()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.readSector()** (4 connections) — `tests/stx_absent_track_logic.cpp`
- *... and 68 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (20 shared connections)
- [Community 314](Community_314.md) (12 shared connections)
- [Community 605](Community_605.md) (10 shared connections)
- [Community 405](Community_405.md) (6 shared connections)
- [Community 419](Community_419.md) (6 shared connections)
- [Community 381](Community_381.md) (5 shared connections)
- [Community 382](Community_382.md) (5 shared connections)
- [Community 143](Community_143.md) (5 shared connections)
- [Community 353](Community_353.md) (5 shared connections)
- [Community 242](Community_242.md) (5 shared connections)
- [Community 293](Community_293.md) (5 shared connections)
- [Community 70](Community_70.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/core/Cpu68k.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`
- `tests/stx_absent_track_logic.cpp`

## Audit Trail

- EXTRACTED: 146 (46%)
- INFERRED: 173 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*