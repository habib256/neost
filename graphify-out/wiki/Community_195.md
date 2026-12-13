# Community 195

> 33 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **size_t** (4 connections)
- **.acsiDmaTransfer()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- **.updateReadAddress()** (3 connections) — `src/io/Fdc.hpp`
- **.writeTrackBuffer()** (3 connections) — `src/io/Fdc.hpp`
- **.onVbl()** (3 connections) — `src/core/Machine.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **dmaMaskAddressHigh()** (3 connections) — `src/io/Fdc.cpp`
- **watchHook** (3 connections) — `src/core/Bus.hpp`
- **Patchs TOS : ce qu'ils contournent (audit du 2026-11-04)** (3 connections) — `docs/HATARI_AUTOMATION.md`
- *... and 8 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (23 shared connections)
- [Community 499](Community_499.md) (14 shared connections)
- [Community 103](Community_103.md) (13 shared connections)
- [Community 290](Community_290.md) (9 shared connections)
- [Community 733](Community_733.md) (8 shared connections)
- [Community 548](Community_548.md) (6 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 9](Community_9.md) (2 shared connections)
- [Community 87](Community_87.md) (2 shared connections)
- [Community 364](Community_364.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 174](Community_174.md) (2 shared connections)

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

## Audit Trail

- EXTRACTED: 61 (43%)
- INFERRED: 80 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*