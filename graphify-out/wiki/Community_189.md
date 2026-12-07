# Community 189

> 60 nodes

## Key Concepts

- **.read8()** (63 connections) — `src/io/Fdc.hpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **.dmaWrite8()** (15 connections) — `src/core/Bus.hpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.fifoPush()** (11 connections) — `src/io/Fdc.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **testAcsiTransfer()** (10 connections) — `tests/acsi_transfer_logic.cpp`
- **.dataLen()** (9 connections) — `src/io/Acsi.hpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Refermés** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.setFdcLine()** (5 connections) — `src/io/Mfp.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- *... and 35 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (52 shared connections)
- [Community 103](Community_103.md) (21 shared connections)
- [Community 190](Community_190.md) (13 shared connections)
- [Community 402](Community_402.md) (10 shared connections)
- [Community 548](Community_548.md) (10 shared connections)
- [Community 14](Community_14.md) (9 shared connections)
- [Community 4](Community_4.md) (8 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 46](Community_46.md) (4 shared connections)
- [Community 360](Community_360.md) (4 shared connections)
- [Community 359](Community_359.md) (3 shared connections)
- [Community 37](Community_37.md) (3 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/StxImage.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 104 (37%)
- INFERRED: 175 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*