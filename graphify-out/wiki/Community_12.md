# Community 12

> 194 nodes

## Key Concepts

- **Fdc** (367 connections) — `src/io/Fdc.hpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.emitSound()** (7 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **Fdc::indexCheckUpdate()** (6 connections) — `src/io/Fdc.cpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.busToFdcCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.cyclesPerRev()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **.indexIncrease()** (5 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCurrentPosBytes()** (5 connections) — `src/io/Fdc.cpp`
- **Fdc::indexInit()** (5 connections) — `src/io/Fdc.cpp`
- *... and 169 more nodes in this community*

## Relationships

- [Community 9](Community_9.md) (83 shared connections)
- [Community 52](Community_52.md) (69 shared connections)
- [Community 621](Community_621.md) (33 shared connections)
- [Community 264](Community_264.md) (19 shared connections)
- [Community 19](Community_19.md) (12 shared connections)
- [Community 673](Community_673.md) (12 shared connections)
- [Community 548](Community_548.md) (12 shared connections)
- [Community 103](Community_103.md) (8 shared connections)
- [Community 245](Community_245.md) (7 shared connections)
- [Community 359](Community_359.md) (6 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 7](Community_7.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 448 (75%)
- INFERRED: 151 (25%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*