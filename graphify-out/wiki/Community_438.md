# Community 438

> 48 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (18 connections) — `src/io/Fdc.cpp`
- **.dmaWrite8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (16 connections) — `src/core/Bus.hpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.fifoPush()** (13 connections) — `src/io/Fdc.hpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **dmaAddressMask()** (12 connections) — `src/io/Fdc.cpp`
- **.billDmaCycles()** (11 connections) — `src/io/Fdc.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **Fdc::onFalconScsiEvent()** (10 connections) — `src/io/Fdc.cpp`
- **Fdc::falconScsiDma()** (9 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.peripheralReset()** (7 connections) — `src/core/Bus.hpp`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::flushPartialFifo()** (5 connections) — `src/io/Fdc.cpp`
- **diskDmaCapacity()** (5 connections) — `src/io/Fdc.cpp`
- **dmaMaskAddressHigh()** (5 connections) — `src/io/Fdc.cpp`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- *... and 23 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (41 shared connections)
- [Community 14](Community_14.md) (18 shared connections)
- [Community 683](Community_683.md) (16 shared connections)
- [Community 103](Community_103.md) (11 shared connections)
- [Community 158](Community_158.md) (10 shared connections)
- [Community 548](Community_548.md) (9 shared connections)
- [Community 244](Community_244.md) (6 shared connections)
- [Community 3](Community_3.md) (4 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 518](Community_518.md) (2 shared connections)
- [Community 221](Community_221.md) (2 shared connections)
- [Community 20](Community_20.md) (2 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 105 (45%)
- INFERRED: 129 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*