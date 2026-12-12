# Community 12

> 191 nodes

## Key Concepts

- **Fdc** (366 connections) — `src/io/Fdc.hpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.ttHdFloppy()** (5 connections) — `src/core/Bus.hpp`
- **Fdc::syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.cpp`
- **Fdc::updateTtDiskChange()** (5 connections) — `src/io/Fdc.cpp`
- **Ncr5380** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (4 connections) — `src/io/Fdc.hpp`
- **.isWrite()** (4 connections) — `src/io/Acsi.hpp`
- **.sectorsCountView()** (4 connections) — `src/io/StxImage.hpp`
- *... and 166 more nodes in this community*

## Relationships

- [Community 9](Community_9.md) (146 shared connections)
- [Community 467](Community_467.md) (33 shared connections)
- [Community 187](Community_187.md) (26 shared connections)
- [Community 103](Community_103.md) (22 shared connections)
- [Community 158](Community_158.md) (9 shared connections)
- [Community 548](Community_548.md) (9 shared connections)
- [Community 67](Community_67.md) (9 shared connections)
- [Community 19](Community_19.md) (8 shared connections)
- [Community 41](Community_41.md) (8 shared connections)
- [Community 292](Community_292.md) (7 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 96](Community_96.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 429 (74%)
- INFERRED: 153 (26%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*