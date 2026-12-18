# Community 314

> 57 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **.fifoPush()** (12 connections) — `src/io/Fdc.hpp`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **testAcsiTransfer()** (10 connections) — `tests/acsi_transfer_logic.cpp`
- **.dataLen()** (9 connections) — `src/io/Acsi.hpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.peripheralReset()** (6 connections) — `src/core/Bus.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **.setFdcLine()** (5 connections) — `src/io/Mfp.hpp`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- *... and 32 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (46 shared connections)
- [Community 51](Community_51.md) (22 shared connections)
- [Community 103](Community_103.md) (21 shared connections)
- [Community 14](Community_14.md) (13 shared connections)
- [Community 206](Community_206.md) (12 shared connections)
- [Community 548](Community_548.md) (9 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 7](Community_7.md) (5 shared connections)
- [Community 419](Community_419.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 67](Community_67.md) (5 shared connections)
- [Community 782](Community_782.md) (4 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/StxImage.hpp`
- `tests/acsi_transfer_logic.cpp`

## Audit Trail

- EXTRACTED: 117 (46%)
- INFERRED: 139 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*