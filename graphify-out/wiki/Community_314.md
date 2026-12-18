# Community 314

> 92 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (28 connections) — `tests/stx_raw_track_wrap_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FdcRig** (16 connections) — `tests/selftest_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (6 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/stx_raw_track_wrap_logic.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.read()** (5 connections) — `tests/stx_raw_track_wrap_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.readReg()** (4 connections) — `src/io/Ncr5380.hpp`
- **.mode()** (4 connections) — `tests/stx_raw_track_wrap_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.data()** (4 connections) — `tests/stx_raw_track_wrap_logic.cpp`
- **.armIndex()** (4 connections) — `tests/stx_raw_track_wrap_logic.cpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- *... and 67 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (21 shared connections)
- [Community 461](Community_461.md) (10 shared connections)
- [Community 592](Community_592.md) (10 shared connections)
- [Community 9](Community_9.md) (10 shared connections)
- [Community 481](Community_481.md) (6 shared connections)
- [Community 287](Community_287.md) (5 shared connections)
- [Community 359](Community_359.md) (5 shared connections)
- [Community 143](Community_143.md) (5 shared connections)
- [Community 353](Community_353.md) (5 shared connections)
- [Community 242](Community_242.md) (5 shared connections)
- [Community 382](Community_382.md) (5 shared connections)
- [Community 293](Community_293.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/selftest_logic.cpp`
- `tests/stx_raw_track_wrap_logic.cpp`

## Audit Trail

- EXTRACTED: 133 (42%)
- INFERRED: 186 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*