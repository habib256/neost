# Community 264

> 166 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (27 connections) — `tests/stx_deleted_track_logic.cpp`
- **Rig** (23 connections) — `tests/fdc_track_id_location_logic.cpp`
- **FdcRig** (22 connections) — `tests/fuzz_diskimage.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FdcRig** (16 connections) — `tests/selftest_logic.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.data()** (6 connections) — `tests/fuzz_diskimage.cpp`
- **.reg()** (6 connections) — `tests/stx_deleted_track_logic.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.mode()** (5 connections) — `tests/fuzz_diskimage.cpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_track_id_location_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_track_id_location_logic.cpp`
- **.read()** (5 connections) — `tests/stx_deleted_track_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- *... and 141 more nodes in this community*

## Relationships

- [Community 593](Community_593.md) (35 shared connections)
- [Community 12](Community_12.md) (28 shared connections)
- [Community 899](Community_899.md) (7 shared connections)
- [Community 103](Community_103.md) (5 shared connections)
- [Community 363](Community_363.md) (5 shared connections)
- [Community 353](Community_353.md) (5 shared connections)
- [Community 242](Community_242.md) (5 shared connections)
- [Community 127](Community_127.md) (5 shared connections)
- [Community 256](Community_256.md) (5 shared connections)
- [Community 509](Community_509.md) (5 shared connections)
- [Community 229](Community_229.md) (5 shared connections)
- [Community 34](Community_34.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_track_id_location_logic.cpp`
- `tests/fuzz_diskimage.cpp`
- `tests/selftest_logic.cpp`
- `tests/stx_deleted_track_logic.cpp`

## Audit Trail

- EXTRACTED: 235 (56%)
- INFERRED: 183 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*