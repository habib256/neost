# Community 12

> 196 nodes

## Key Concepts

- **Fdc** (343 connections) — `src/io/Fdc.hpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::updateReadTrack()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::updateWriteTrack()** (17 connections) — `src/io/Fdc.cpp`
- **.nextSectorID()** (16 connections) — `src/io/Fdc.hpp`
- **.updateStr()** (16 connections) — `src/io/Fdc.hpp`
- **.cmdComplete()** (15 connections) — `src/io/Fdc.hpp`
- **Fdc::updateReadAddress()** (15 connections) — `src/io/Fdc.cpp`
- **Fdc::updateReadSectors()** (15 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (15 connections) — `docs/MAME_DIVERGENCES.md`
- **Fdc::updateWriteSectors()** (14 connections) — `src/io/Fdc.cpp`
- **4. FDC / DMA disque / ACSI — `Fdc.cpp`, `StxImage.cpp`, `IpfImage.cpp`, `Acsi.cpp` ↔ `fdc.c`, `floppy.c`, `floppies/*`, `hdc.c`** (14 connections) — `docs/HATARI_MAPPING.md`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **.fifoPush()** (13 connections) — `src/io/Fdc.hpp`
- **.setMotorOn()** (13 connections) — `src/io/Fdc.hpp`
- **.transferDelay()** (13 connections) — `src/io/Fdc.hpp`
- **Fdc::writeTrackBuffer()** (13 connections) — `src/io/Fdc.cpp`
- **.billDmaCycles()** (12 connections) — `src/io/Fdc.hpp`
- **dmaAddressMask()** (12 connections) — `src/io/Fdc.cpp`
- **.bufferAdd()** (11 connections) — `src/io/Fdc.hpp`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.readAddressST()** (10 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (10 connections) — `src/io/Fdc.hpp`
- **.spinWaitDelay()** (10 connections) — `src/io/Fdc.hpp`
- *... and 171 more nodes in this community*

## Relationships

- [Community 19](Community_19.md) (186 shared connections)
- [Community 52](Community_52.md) (37 shared connections)
- [Community 158](Community_158.md) (21 shared connections)
- [Community 103](Community_103.md) (20 shared connections)
- [Community 541](Community_541.md) (14 shared connections)
- [Community 855](Community_855.md) (12 shared connections)
- [Community 6](Community_6.md) (9 shared connections)
- [Community 314](Community_314.md) (8 shared connections)
- [Community 48](Community_48.md) (7 shared connections)
- [Community 57](Community_57.md) (6 shared connections)
- [Community 899](Community_899.md) (6 shared connections)
- [Community 244](Community_244.md) (6 shared connections)

## Source Files

- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/archive/CHANGELOG_0.5_et_avant.md`
- `docs/archive/CHANGELOG_0.6.md`
- `docs/archive/CHANGELOG_0.7.md`
- `src/core/Bus.hpp`
- `src/core/YM2149.hpp`
- `src/headless/TtLan.cpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 564 (72%)
- INFERRED: 217 (28%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*