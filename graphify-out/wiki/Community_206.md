# Community 206

> 83 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_written_marks_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_written_marks_logic.cpp`
- **.dma()** (5 connections) — `tests/fdc_written_marks_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_written_marks_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_written_marks_logic.cpp`
- **.command()** (4 connections) — `tests/fdc_written_marks_logic.cpp`
- *... and 58 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (33 shared connections)
- [Community 419](Community_419.md) (12 shared connections)
- [Community 605](Community_605.md) (6 shared connections)
- [Community 28](Community_28.md) (6 shared connections)
- [Community 462](Community_462.md) (5 shared connections)
- [Community 381](Community_381.md) (5 shared connections)
- [Community 382](Community_382.md) (5 shared connections)
- [Community 143](Community_143.md) (5 shared connections)
- [Community 353](Community_353.md) (5 shared connections)
- [Community 242](Community_242.md) (5 shared connections)
- [Community 543](Community_543.md) (5 shared connections)
- [Community 293](Community_293.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_written_marks_logic.cpp`

## Audit Trail

- EXTRACTED: 119 (37%)
- INFERRED: 202 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*