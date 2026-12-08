# Community 276

> 118 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (26 connections) — `tests/fdc_media_change_logic.cpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/fdc_media_change_logic.cpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_media_change_logic.cpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.mode()** (4 connections) — `tests/fdc_media_change_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- *... and 93 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (31 shared connections)
- [Community 627](Community_627.md) (16 shared connections)
- [Community 306](Community_306.md) (12 shared connections)
- [Community 114](Community_114.md) (8 shared connections)
- [Community 460](Community_460.md) (5 shared connections)
- [Community 104](Community_104.md) (5 shared connections)
- [Community 176](Community_176.md) (5 shared connections)
- [Community 168](Community_168.md) (5 shared connections)
- [Community 128](Community_128.md) (5 shared connections)
- [Community 194](Community_194.md) (5 shared connections)
- [Community 262](Community_262.md) (5 shared connections)
- [Community 151](Community_151.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Cpu68k.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`

## Audit Trail

- EXTRACTED: 164 (46%)
- INFERRED: 193 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*