# Community 82

> 46 nodes

## Key Concepts

- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **testAcsiTransfer()** (10 connections) — `tests/acsi_transfer_logic.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **.dataLen()** (9 connections) — `src/io/Acsi.hpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.setDriveEnabled()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- **.mode()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.data()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.address()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.command()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.busy()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- *... and 21 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (37 shared connections)
- [Community 103](Community_103.md) (20 shared connections)
- [Community 88](Community_88.md) (12 shared connections)
- [Community 548](Community_548.md) (9 shared connections)
- [Community 435](Community_435.md) (4 shared connections)
- [Community 248](Community_248.md) (3 shared connections)
- [Community 653](Community_653.md) (3 shared connections)
- [Community 44](Community_44.md) (3 shared connections)
- [Community 18](Community_18.md) (3 shared connections)
- [Community 327](Community_327.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 275](Community_275.md) (2 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 63 (30%)
- INFERRED: 144 (70%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*