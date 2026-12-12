# Community 195

> 102 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **FdcRig** (16 connections) — `tests/selftest_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- **size_t** (4 connections)
- **.acsiDmaTransfer()** (3 connections) — `src/io/Fdc.hpp`
- *... and 77 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (27 shared connections)
- [Community 214](Community_214.md) (19 shared connections)
- [Community 499](Community_499.md) (19 shared connections)
- [Community 14](Community_14.md) (15 shared connections)
- [Community 103](Community_103.md) (13 shared connections)
- [Community 186](Community_186.md) (9 shared connections)
- [Community 26](Community_26.md) (7 shared connections)
- [Community 262](Community_262.md) (5 shared connections)
- [Community 247](Community_247.md) (5 shared connections)
- [Community 241](Community_241.md) (5 shared connections)
- [Community 228](Community_228.md) (5 shared connections)
- [Community 158](Community_158.md) (5 shared connections)

## Source Files

- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Machine.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 149 (41%)
- INFERRED: 214 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*