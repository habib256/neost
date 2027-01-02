# Community 373

> 114 nodes

## Key Concepts

- **.write8()** (92 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (22 connections) — `tests/stx_data_crc_write_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.refreshDriveSide()** (10 connections) — `src/io/Fdc.hpp`
- **FDC — refermés** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (6 connections) — `src/io/Fdc.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.command()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.mode()** (4 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.data()** (4 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_transfer_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- *... and 89 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (20 shared connections)
- [Community 52](Community_52.md) (18 shared connections)
- [Community 193](Community_193.md) (13 shared connections)
- [Community 19](Community_19.md) (10 shared connections)
- [Community 355](Community_355.md) (10 shared connections)
- [Community 6](Community_6.md) (8 shared connections)
- [Community 899](Community_899.md) (5 shared connections)
- [Community 419](Community_419.md) (5 shared connections)
- [Community 671](Community_671.md) (5 shared connections)
- [Community 158](Community_158.md) (5 shared connections)
- [Community 185](Community_185.md) (5 shared connections)
- [Community 246](Community_246.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/core/Cpu68k.hpp`
- `src/io/Fdc.hpp`
- `src/io/StxImage.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/stx_data_crc_write_logic.cpp`

## Audit Trail

- EXTRACTED: 157 (45%)
- INFERRED: 191 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*