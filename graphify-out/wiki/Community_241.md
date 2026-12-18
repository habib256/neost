# Community 241

> 23 nodes

## Key Concepts

- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.fifoPush()** (11 connections) — `src/io/Fdc.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **.megaSteCacheFlushIfEnabled()** (9 connections) — `src/core/Bus.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **GemdosHd::flushCache()** (5 connections) — `src/io/GemdosHd.cpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **size_t** (4 connections)
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (4 connections) — `docs/FX68K_BENCH.md`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- **.updateReadAddress()** (3 connections) — `src/io/Fdc.hpp`
- **.writeTrackBuffer()** (3 connections) — `src/io/Fdc.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **dmaMaskAddressHigh()** (3 connections) — `src/io/Fdc.cpp`
- **.megaSteCacheEnabled()** (2 connections) — `src/core/Bus.hpp`
- **Scheduler** (1 connections)

## Relationships

- [Community 12](Community_12.md) (20 shared connections)
- [Community 499](Community_499.md) (8 shared connections)
- [Community 71](Community_71.md) (6 shared connections)
- [Community 382](Community_382.md) (6 shared connections)
- [Community 103](Community_103.md) (6 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 175](Community_175.md) (3 shared connections)
- [Community 592](Community_592.md) (2 shared connections)
- [Community 359](Community_359.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 574](Community_574.md) (2 shared connections)
- [Community 405](Community_405.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`

## Audit Trail

- EXTRACTED: 49 (45%)
- INFERRED: 59 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*