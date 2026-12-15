# Community 140

> 35 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **size_t** (4 connections)
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (4 connections) — `docs/FX68K_BENCH.md`
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.updateReadAddress()** (3 connections) — `src/io/Fdc.hpp`
- **.writeTrackBuffer()** (3 connections) — `src/io/Fdc.hpp`
- **.onVbl()** (3 connections) — `src/core/Machine.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **Fdc::onAcsiIrq()** (3 connections) — `src/io/Fdc.cpp`
- **dmaMaskAddressHigh()** (3 connections) — `src/io/Fdc.cpp`
- *... and 10 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (17 shared connections)
- [Community 499](Community_499.md) (13 shared connections)
- [Community 103](Community_103.md) (13 shared connections)
- [Community 14](Community_14.md) (11 shared connections)
- [Community 100](Community_100.md) (9 shared connections)
- [Community 174](Community_174.md) (8 shared connections)
- [Community 71](Community_71.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 548](Community_548.md) (3 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 562](Community_562.md) (2 shared connections)
- [Community 27](Community_27.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 63 (44%)
- INFERRED: 80 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*