# Community 12

> 196 nodes

## Key Concepts

- **Fdc** (366 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.readTrackStx()** (14 connections) — `src/io/Fdc.hpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **.nextSectorIDStx()** (8 connections) — `src/io/Fdc.hpp`
- **.readSectorStx()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.bytesPerTrackStx()** (7 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.densityFactor()** (6 connections) — `src/io/Fdc.hpp`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **.rngNext()** (6 connections) — `src/io/Fdc.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (6 connections) — `CHANGELOG.md`
- **.busToFdcCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.captureTurn()** (5 connections) — `src/io/Fdc.hpp`
- *... and 171 more nodes in this community*

## Relationships

- [Community 9](Community_9.md) (110 shared connections)
- [Community 100](Community_100.md) (50 shared connections)
- [Community 467](Community_467.md) (33 shared connections)
- [Community 187](Community_187.md) (22 shared connections)
- [Community 103](Community_103.md) (16 shared connections)
- [Community 6](Community_6.md) (11 shared connections)
- [Community 158](Community_158.md) (10 shared connections)
- [Community 548](Community_548.md) (9 shared connections)
- [Community 136](Community_136.md) (8 shared connections)
- [Community 96](Community_96.md) (6 shared connections)
- [Community 359](Community_359.md) (5 shared connections)
- [Community 41](Community_41.md) (5 shared connections)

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

- EXTRACTED: 448 (72%)
- INFERRED: 176 (28%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*