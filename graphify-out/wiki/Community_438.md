# Community 438

> 32 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (18 connections) — `src/io/Fdc.cpp`
- **dmaAddressMask()** (12 connections) — `src/io/Fdc.cpp`
- **.billDmaCycles()** (11 connections) — `src/io/Fdc.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::flushPartialFifo()** (5 connections) — `src/io/Fdc.cpp`
- **GemdosHd::flushCache()** (5 connections) — `src/io/GemdosHd.cpp`
- **dmaMaskAddressHigh()** (5 connections) — `src/io/Fdc.cpp`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.isWrite()** (4 connections) — `src/io/Acsi.hpp`
- **Fdc::prefetchWrite()** (4 connections) — `src/io/Fdc.cpp`
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (3 connections) — `docs/FX68K_BENCH.md`
- **Patchs TOS : ce qu'ils contournent (audit du 2026-11-04)** (3 connections) — `docs/HATARI_AUTOMATION.md`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.byteCount()** (2 connections) — `src/io/Acsi.hpp`
- *... and 7 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (33 shared connections)
- [Community 14](Community_14.md) (11 shared connections)
- [Community 103](Community_103.md) (10 shared connections)
- [Community 244](Community_244.md) (7 shared connections)
- [Community 363](Community_363.md) (6 shared connections)
- [Community 548](Community_548.md) (6 shared connections)
- [Community 3](Community_3.md) (2 shared connections)
- [Community 418](Community_418.md) (2 shared connections)
- [Community 26](Community_26.md) (1 shared connections)
- [Community 746](Community_746.md) (1 shared connections)
- [Community 464](Community_464.md) (1 shared connections)
- [Community 17](Community_17.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`

## Audit Trail

- EXTRACTED: 60 (45%)
- INFERRED: 72 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*