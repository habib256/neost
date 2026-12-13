# Community 195

> 43 nodes

## Key Concepts

- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **.finish()** (5 connections) — `tests/fdc_register_logic.cpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **size_t** (4 connections)
- **.acsiDmaTransfer()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.updateReadAddress()** (3 connections) — `src/io/Fdc.hpp`
- **.writeTrackBuffer()** (3 connections) — `src/io/Fdc.hpp`
- **.onVbl()** (3 connections) — `src/core/Machine.hpp`
- **.mode()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.data()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.address()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.command()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.busy()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- *... and 18 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (25 shared connections)
- [Community 377](Community_377.md) (13 shared connections)
- [Community 499](Community_499.md) (12 shared connections)
- [Community 103](Community_103.md) (12 shared connections)
- [Community 51](Community_51.md) (7 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 733](Community_733.md) (5 shared connections)
- [Community 548](Community_548.md) (4 shared connections)
- [Community 87](Community_87.md) (3 shared connections)
- [Community 451](Community_451.md) (3 shared connections)
- [Community 20](Community_20.md) (3 shared connections)
- [Community 174](Community_174.md) (3 shared connections)

## Source Files

- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Machine.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 68 (34%)
- INFERRED: 130 (66%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*