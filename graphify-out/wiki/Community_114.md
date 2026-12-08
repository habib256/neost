# Community 114

> 114 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (26 connections) — `tests/fdc_live_media_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FdcRig** (16 connections) — `tests/selftest_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/fdc_live_media_logic.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_live_media_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_live_media_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_live_media_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- *... and 89 more nodes in this community*

## Relationships

- [Community 653](Community_653.md) (27 shared connections)
- [Community 12](Community_12.md) (27 shared connections)
- [Community 23](Community_23.md) (9 shared connections)
- [Community 460](Community_460.md) (6 shared connections)
- [Community 79](Community_79.md) (5 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 228](Community_228.md) (5 shared connections)
- [Community 264](Community_264.md) (5 shared connections)
- [Community 157](Community_157.md) (5 shared connections)
- [Community 212](Community_212.md) (5 shared connections)
- [Community 128](Community_128.md) (5 shared connections)
- [Community 172](Community_172.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_live_media_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 158 (45%)
- INFERRED: 194 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*