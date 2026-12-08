# Community 276

> 88 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **Rig** (23 connections) — `tests/ipf_image_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.reg()** (7 connections) — `tests/ipf_image_logic.cpp`
- **.dma()** (7 connections) — `tests/ipf_image_logic.cpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **.mode()** (6 connections) — `tests/ipf_image_logic.cpp`
- **.data()** (6 connections) — `tests/ipf_image_logic.cpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.writeSector()** (5 connections) — `tests/ipf_image_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.transitionForceWprt()** (4 connections) — `src/io/Fdc.hpp`
- *... and 63 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (48 shared connections)
- [Community 103](Community_103.md) (14 shared connections)
- [Community 627](Community_627.md) (9 shared connections)
- [Community 243](Community_243.md) (7 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 247](Community_247.md) (5 shared connections)
- [Community 275](Community_275.md) (5 shared connections)
- [Community 281](Community_281.md) (5 shared connections)
- [Community 176](Community_176.md) (5 shared connections)
- [Community 168](Community_168.md) (5 shared connections)
- [Community 233](Community_233.md) (5 shared connections)
- [Community 128](Community_128.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/io/Acsi.hpp`
- `src/io/Fdc.hpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`
- `tests/ipf_image_logic.cpp`

## Audit Trail

- EXTRACTED: 132 (39%)
- INFERRED: 209 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*