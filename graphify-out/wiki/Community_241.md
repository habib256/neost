# Community 241

> 51 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **testAcsiCapacityLimit()** (13 connections) — `tests/acsi_capacity_limit_logic.cpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.fifoPush()** (11 connections) — `src/io/Fdc.hpp`
- **.selectTarget()** (10 connections) — `src/io/Acsi.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **testAcsiLargeBounds()** (10 connections) — `tests/acsi_large_bounds_logic.cpp`
- **testAcsiTransfer()** (10 connections) — `tests/acsi_transfer_logic.cpp`
- **.dataLen()** (9 connections) — `src/io/Acsi.hpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.readBuffer()** (7 connections) — `src/io/Acsi.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **send()** (6 connections) — `tests/acsi_capacity_limit_logic.cpp`
- **sense()** (6 connections) — `tests/acsi_large_bounds_logic.cpp`
- *... and 26 more nodes in this community*

## Relationships

- [Community 103](Community_103.md) (29 shared connections)
- [Community 12](Community_12.md) (26 shared connections)
- [Community 14](Community_14.md) (15 shared connections)
- [Community 499](Community_499.md) (15 shared connections)
- [Community 548](Community_548.md) (12 shared connections)
- [Community 382](Community_382.md) (10 shared connections)
- [Community 52](Community_52.md) (9 shared connections)
- [Community 633](Community_633.md) (8 shared connections)
- [Community 9](Community_9.md) (6 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 405](Community_405.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/acsi_capacity_limit_logic.cpp`
- `tests/acsi_large_bounds_logic.cpp`
- `tests/acsi_transfer_logic.cpp`

## Audit Trail

- EXTRACTED: 101 (41%)
- INFERRED: 147 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*