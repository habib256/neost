# Community 12

> 204 nodes

## Key Concepts

- **Fdc** (367 connections) — `src/io/Fdc.hpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.emitSound()** (7 connections) — `src/io/Fdc.hpp`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCheckUpdate()** (6 connections) — `src/io/Fdc.cpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.wrMsteCtl()** (5 connections) — `src/core/Bus.hpp`
- **.busToFdcCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.cyclesPerRev()** (5 connections) — `src/io/Fdc.hpp`
- **.indexIncrease()** (5 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCurrentPosBytes()** (5 connections) — `src/io/Fdc.cpp`
- **Fdc::indexInit()** (5 connections) — `src/io/Fdc.cpp`
- *... and 179 more nodes in this community*

## Relationships

- [Community 52](Community_52.md) (77 shared connections)
- [Community 9](Community_9.md) (74 shared connections)
- [Community 621](Community_621.md) (35 shared connections)
- [Community 264](Community_264.md) (24 shared connections)
- [Community 103](Community_103.md) (17 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 548](Community_548.md) (8 shared connections)
- [Community 19](Community_19.md) (7 shared connections)
- [Community 96](Community_96.md) (7 shared connections)
- [Community 435](Community_435.md) (6 shared connections)
- [Community 88](Community_88.md) (6 shared connections)
- [Community 474](Community_474.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 457 (73%)
- INFERRED: 166 (27%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*