# Community 100

> 101 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (26 connections) — `tests/stx_written_track_logic.cpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (6 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/stx_written_track_logic.cpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/stx_written_track_logic.cpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.mode()** (4 connections) — `tests/stx_written_track_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_transfer_logic.cpp`
- **.data()** (4 connections) — `tests/stx_written_track_logic.cpp`
- *... and 76 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (20 shared connections)
- [Community 174](Community_174.md) (17 shared connections)
- [Community 24](Community_24.md) (12 shared connections)
- [Community 451](Community_451.md) (10 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 474](Community_474.md) (5 shared connections)
- [Community 321](Community_321.md) (5 shared connections)
- [Community 241](Community_241.md) (5 shared connections)
- [Community 197](Community_197.md) (5 shared connections)
- [Community 142](Community_142.md) (5 shared connections)
- [Community 293](Community_293.md) (5 shared connections)
- [Community 435](Community_435.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Cpu68k.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`
- `tests/stx_written_track_logic.cpp`

## Audit Trail

- EXTRACTED: 141 (43%)
- INFERRED: 189 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*