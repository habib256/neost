# Community 481

> 31 nodes

## Key Concepts

- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **.megaSteCacheFlushIfEnabled()** (9 connections) — `src/core/Bus.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.wrMsteCtl()** (5 connections) — `src/core/Bus.hpp`
- **GemdosHd::flushCache()** (5 connections) — `src/io/GemdosHd.cpp`
- **.megaSteCacheFlush()** (4 connections) — `src/core/Bus.hpp`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (4 connections) — `docs/FX68K_BENCH.md`
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **La sélection de lecteur du PSG atteint enfin le FDC (`D-PSG`) (2026-08-25)** (3 connections) — `CHANGELOG.md`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.megaSteCacheEnabled()** (2 connections) — `src/core/Bus.hpp`
- *... and 6 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (23 shared connections)
- [Community 103](Community_103.md) (9 shared connections)
- [Community 314](Community_314.md) (6 shared connections)
- [Community 499](Community_499.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 175](Community_175.md) (4 shared connections)
- [Community 51](Community_51.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 548](Community_548.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 405](Community_405.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`

## Audit Trail

- EXTRACTED: 52 (43%)
- INFERRED: 70 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*