# Community 88

> 119 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (26 connections) — `tests/fdc_live_media_logic.cpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/fdc_live_media_logic.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_live_media_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.mode()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.mode()** (4 connections) — `tests/fdc_live_media_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_transfer_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_live_media_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- *... and 94 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (24 shared connections)
- [Community 627](Community_627.md) (14 shared connections)
- [Community 243](Community_243.md) (10 shared connections)
- [Community 44](Community_44.md) (9 shared connections)
- [Community 442](Community_442.md) (7 shared connections)
- [Community 200](Community_200.md) (5 shared connections)
- [Community 176](Community_176.md) (5 shared connections)
- [Community 233](Community_233.md) (5 shared connections)
- [Community 128](Community_128.md) (5 shared connections)
- [Community 194](Community_194.md) (5 shared connections)
- [Community 123](Community_123.md) (5 shared connections)
- [Community 151](Community_151.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_live_media_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`

## Audit Trail

- EXTRACTED: 163 (47%)
- INFERRED: 182 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*