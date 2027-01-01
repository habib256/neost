# Community 587

> 57 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (18 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (15 connections) — `docs/MAME_DIVERGENCES.md`
- **.billDmaCycles()** (12 connections) — `src/io/Fdc.hpp`
- **dmaAddressMask()** (12 connections) — `src/io/Fdc.cpp`
- **Image** (10 connections) — `src/util/WorkstationStarter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.refreshDriveSide()** (10 connections) — `src/io/Fdc.hpp`
- **Index** (9 connections) — `src/util/WorkstationStarter.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `docs/archive/CHANGELOG_0.6.md`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **WD1772 : fiche et relevés sur disquettes** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::flushPartialFifo()** (5 connections) — `src/io/Fdc.cpp`
- **dmaMaskAddressHigh()** (5 connections) — `src/io/Fdc.cpp`
- **FDC — écarts voulus (ne pas réaligner)** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **Fdc::prefetchWrite()** (4 connections) — `src/io/Fdc.cpp`
- **ACSI — écarts voulus (ne pas réaligner)** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- *... and 32 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (41 shared connections)
- [Community 14](Community_14.md) (13 shared connections)
- [Community 158](Community_158.md) (11 shared connections)
- [Community 103](Community_103.md) (10 shared connections)
- [Community 548](Community_548.md) (5 shared connections)
- [Community 244](Community_244.md) (4 shared connections)
- [Community 52](Community_52.md) (3 shared connections)
- [Community 102](Community_102.md) (3 shared connections)
- [Community 3](Community_3.md) (3 shared connections)
- [Community 36](Community_36.md) (3 shared connections)
- [Community 899](Community_899.md) (2 shared connections)
- [Community 647](Community_647.md) (2 shared connections)

## Source Files

- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/archive/CHANGELOG_0.6.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/util/WorkstationStarter.hpp`

## Audit Trail

- EXTRACTED: 90 (48%)
- INFERRED: 98 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*