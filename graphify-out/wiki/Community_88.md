# Community 88

> 106 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **FdcRig** (22 connections) — `tests/fuzz_diskimage.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.data()** (6 connections) — `tests/fuzz_diskimage.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/fuzz_diskimage.cpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.readReg()** (4 connections) — `src/io/Ncr5380.hpp`
- **.reg()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.dma()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.cmd()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.prepare()** (4 connections) — `tests/acsi_transfer_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- **.falconScsiDma()** (3 connections) — `src/io/Fdc.hpp`
- *... and 81 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (19 shared connections)
- [Community 653](Community_653.md) (11 shared connections)
- [Community 327](Community_327.md) (11 shared connections)
- [Community 153](Community_153.md) (11 shared connections)
- [Community 553](Community_553.md) (6 shared connections)
- [Community 548](Community_548.md) (5 shared connections)
- [Community 200](Community_200.md) (5 shared connections)
- [Community 125](Community_125.md) (5 shared connections)
- [Community 233](Community_233.md) (5 shared connections)
- [Community 215](Community_215.md) (5 shared connections)
- [Community 191](Community_191.md) (5 shared connections)
- [Community 206](Community_206.md) (5 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fuzz_diskimage.cpp`

## Audit Trail

- EXTRACTED: 150 (47%)
- INFERRED: 167 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*