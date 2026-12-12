# Community 195

> 88 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FdcRig** (16 connections) — `tests/selftest_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.readReg()** (4 connections) — `src/io/Ncr5380.hpp`
- **.mode()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_transfer_logic.cpp`
- **size_t** (4 connections)
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- *... and 63 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (26 shared connections)
- [Community 499](Community_499.md) (11 shared connections)
- [Community 467](Community_467.md) (10 shared connections)
- [Community 214](Community_214.md) (9 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 26](Community_26.md) (5 shared connections)
- [Community 247](Community_247.md) (5 shared connections)
- [Community 222](Community_222.md) (5 shared connections)
- [Community 241](Community_241.md) (5 shared connections)
- [Community 228](Community_228.md) (5 shared connections)
- [Community 158](Community_158.md) (5 shared connections)
- [Community 287](Community_287.md) (5 shared connections)

## Source Files

- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 132 (42%)
- INFERRED: 181 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*