# Community 206

> 126 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (22 connections) — `tests/stx_data_crc_write_logic.cpp`
- **FdcRig** (22 connections) — `tests/fuzz_diskimage.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (21 connections) — `tests/fdc_mount_guard_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.data()** (6 connections) — `tests/fuzz_diskimage.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/fuzz_diskimage.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.command()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.data()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.cmd()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.transitionForceWprt()** (4 connections) — `src/io/Fdc.hpp`
- **.readReg()** (4 connections) — `src/io/Ncr5380.hpp`
- *... and 101 more nodes in this community*

## Relationships

- [Community 419](Community_419.md) (26 shared connections)
- [Community 12](Community_12.md) (25 shared connections)
- [Community 548](Community_548.md) (5 shared connections)
- [Community 273](Community_273.md) (5 shared connections)
- [Community 539](Community_539.md) (5 shared connections)
- [Community 143](Community_143.md) (5 shared connections)
- [Community 353](Community_353.md) (5 shared connections)
- [Community 242](Community_242.md) (5 shared connections)
- [Community 360](Community_360.md) (5 shared connections)
- [Community 296](Community_296.md) (5 shared connections)
- [Community 70](Community_70.md) (5 shared connections)
- [Community 264](Community_264.md) (5 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fuzz_diskimage.cpp`
- `tests/stx_data_crc_write_logic.cpp`

## Audit Trail

- EXTRACTED: 184 (52%)
- INFERRED: 171 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*