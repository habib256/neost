# Community 82

> 97 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_track_id_location_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_track_id_location_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_track_id_location_logic.cpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_track_id_location_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_track_id_location_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_transfer_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- **.setDriveEnabled()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.falconScsiDma()** (3 connections) — `src/io/Fdc.hpp`
- *... and 72 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (26 shared connections)
- [Community 46](Community_46.md) (12 shared connections)
- [Community 14](Community_14.md) (10 shared connections)
- [Community 327](Community_327.md) (9 shared connections)
- [Community 72](Community_72.md) (9 shared connections)
- [Community 332](Community_332.md) (5 shared connections)
- [Community 168](Community_168.md) (5 shared connections)
- [Community 200](Community_200.md) (5 shared connections)
- [Community 125](Community_125.md) (5 shared connections)
- [Community 233](Community_233.md) (5 shared connections)
- [Community 150](Community_150.md) (5 shared connections)
- [Community 191](Community_191.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_track_id_location_logic.cpp`

## Audit Trail

- EXTRACTED: 131 (41%)
- INFERRED: 189 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*