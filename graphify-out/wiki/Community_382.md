# Community 382

> 95 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (22 connections) — `tests/stx_data_crc_write_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.command()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.mode()** (4 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.data()** (4 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- **.finish()** (4 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.setDriveEnabled()** (4 connections) — `src/io/Fdc.hpp`
- **.falconScsiDma()** (3 connections) — `src/io/Fdc.hpp`
- *... and 70 more nodes in this community*

## Relationships

- [Community 592](Community_592.md) (19 shared connections)
- [Community 12](Community_12.md) (18 shared connections)
- [Community 405](Community_405.md) (6 shared connections)
- [Community 499](Community_499.md) (6 shared connections)
- [Community 241](Community_241.md) (6 shared connections)
- [Community 103](Community_103.md) (5 shared connections)
- [Community 242](Community_242.md) (5 shared connections)
- [Community 143](Community_143.md) (5 shared connections)
- [Community 353](Community_353.md) (5 shared connections)
- [Community 142](Community_142.md) (5 shared connections)
- [Community 510](Community_510.md) (5 shared connections)
- [Community 293](Community_293.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/stx_data_crc_write_logic.cpp`

## Audit Trail

- EXTRACTED: 131 (42%)
- INFERRED: 180 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*