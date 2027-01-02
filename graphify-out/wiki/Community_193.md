# Community 193

> 45 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (18 connections) — `src/io/Fdc.cpp`
- **.dmaWrite8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (16 connections) — `src/core/Bus.hpp`
- **FDC WD1772 et DMA** (15 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI — `Fdc.cpp`, `StxImage.cpp`, `IpfImage.cpp`, `Acsi.cpp` ↔ `fdc.c`, `floppy.c`, `floppies/*`, `hdc.c`** (14 connections) — `docs/HATARI_MAPPING.md`
- **.fifoPush()** (13 connections) — `src/io/Fdc.hpp`
- **.billDmaCycles()** (12 connections) — `src/io/Fdc.hpp`
- **dmaAddressMask()** (12 connections) — `src/io/Fdc.cpp`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **Fdc::onFalconScsiEvent()** (10 connections) — `src/io/Fdc.cpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **Fdc::falconScsiDma()** (9 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **WD1772 : fiche et relevés sur disquettes** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::flushPartialFifo()** (5 connections) — `src/io/Fdc.cpp`
- **diskDmaCapacity()** (5 connections) — `src/io/Fdc.cpp`
- **FDC — écarts voulus (ne pas réaligner)** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- *... and 20 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (38 shared connections)
- [Community 19](Community_19.md) (22 shared connections)
- [Community 103](Community_103.md) (15 shared connections)
- [Community 3](Community_3.md) (13 shared connections)
- [Community 373](Community_373.md) (13 shared connections)
- [Community 548](Community_548.md) (10 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 244](Community_244.md) (5 shared connections)
- [Community 102](Community_102.md) (4 shared connections)
- [Community 52](Community_52.md) (3 shared connections)
- [Community 718](Community_718.md) (3 shared connections)
- [Community 117](Community_117.md) (2 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 98 (43%)
- INFERRED: 130 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*