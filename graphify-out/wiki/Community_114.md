# Community 114

> 60 nodes

## Key Concepts

- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.readReg()** (4 connections) — `src/io/Ncr5380.hpp`
- **hasStxSignature()** (4 connections) — `src/io/Fdc.cpp`
- **size_t** (4 connections)
- *... and 35 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (62 shared connections)
- [Community 228](Community_228.md) (14 shared connections)
- [Community 103](Community_103.md) (9 shared connections)
- [Community 23](Community_23.md) (7 shared connections)
- [Community 548](Community_548.md) (7 shared connections)
- [Community 39](Community_39.md) (6 shared connections)
- [Community 467](Community_467.md) (5 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 113](Community_113.md) (4 shared connections)
- [Community 191](Community_191.md) (4 shared connections)
- [Community 37](Community_37.md) (3 shared connections)
- [Community 150](Community_150.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 113 (42%)
- INFERRED: 153 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*