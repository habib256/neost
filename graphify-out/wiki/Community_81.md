# Community 81

> 97 nodes

## Key Concepts

- **.write8()** (88 connections) — `src/io/Fdc.hpp`
- **.read8()** (63 connections) — `src/io/Fdc.hpp`
- **Rig** (26 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.armIndex()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.isWrite()** (4 connections) — `src/io/Acsi.hpp`
- *... and 72 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (29 shared connections)
- [Community 103](Community_103.md) (16 shared connections)
- [Community 4](Community_4.md) (12 shared connections)
- [Community 176](Community_176.md) (10 shared connections)
- [Community 23](Community_23.md) (7 shared connections)
- [Community 24](Community_24.md) (7 shared connections)
- [Community 359](Community_359.md) (5 shared connections)
- [Community 423](Community_423.md) (5 shared connections)
- [Community 215](Community_215.md) (5 shared connections)
- [Community 223](Community_223.md) (5 shared connections)
- [Community 125](Community_125.md) (5 shared connections)
- [Community 233](Community_233.md) (5 shared connections)

## Source Files

- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 144 (40%)
- INFERRED: 217 (60%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*