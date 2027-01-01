# Community 158

> 130 nodes

## Key Concepts

- **.write8()** (92 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (28 connections) — `tests/stx_raw_track_wrap_logic.cpp`
- **Rig** (27 connections) — `tests/stx_deleted_track_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.billDmaCycles()** (11 connections) — `src/io/Fdc.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/stx_deleted_track_logic.cpp`
- **.reg()** (6 connections) — `tests/stx_raw_track_wrap_logic.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.read()** (5 connections) — `tests/stx_deleted_track_logic.cpp`
- **.read()** (5 connections) — `tests/stx_raw_track_wrap_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.mode()** (4 connections) — `tests/stx_deleted_track_logic.cpp`
- **.mode()** (4 connections) — `tests/stx_raw_track_wrap_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_transfer_logic.cpp`
- *... and 105 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (37 shared connections)
- [Community 593](Community_593.md) (16 shared connections)
- [Community 505](Community_505.md) (10 shared connections)
- [Community 531](Community_531.md) (9 shared connections)
- [Community 752](Community_752.md) (6 shared connections)
- [Community 139](Community_139.md) (5 shared connections)
- [Community 419](Community_419.md) (5 shared connections)
- [Community 447](Community_447.md) (5 shared connections)
- [Community 355](Community_355.md) (5 shared connections)
- [Community 185](Community_185.md) (5 shared connections)
- [Community 363](Community_363.md) (5 shared connections)
- [Community 100](Community_100.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/SILICIUM_MESURES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/stx_deleted_track_logic.cpp`
- `tests/stx_raw_track_wrap_logic.cpp`

## Audit Trail

- EXTRACTED: 183 (47%)
- INFERRED: 203 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*