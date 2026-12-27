# Community 264

> 115 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (22 connections) — `tests/stx_data_crc_write_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (21 connections) — `tests/fdc_mount_guard_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.data()** (6 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.reg()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.command()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.cmd()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.transitionForceWprt()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.data()** (4 connections) — `tests/stx_data_crc_write_logic.cpp`
- *... and 90 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (31 shared connections)
- [Community 593](Community_593.md) (22 shared connections)
- [Community 452](Community_452.md) (8 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 485](Community_485.md) (5 shared connections)
- [Community 363](Community_363.md) (5 shared connections)
- [Community 447](Community_447.md) (5 shared connections)
- [Community 242](Community_242.md) (5 shared connections)
- [Community 127](Community_127.md) (5 shared connections)
- [Community 256](Community_256.md) (5 shared connections)
- [Community 241](Community_241.md) (5 shared connections)
- [Community 194](Community_194.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/stx_data_crc_write_logic.cpp`

## Audit Trail

- EXTRACTED: 163 (46%)
- INFERRED: 191 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*