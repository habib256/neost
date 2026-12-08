# Community 114

> 68 nodes

## Key Concepts

- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **testAcsiTransfer()** (10 connections) — `tests/acsi_transfer_logic.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **.dataLen()** (9 connections) — `src/io/Acsi.hpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.peripheralReset()** (6 connections) — `src/core/Bus.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **9. CPU / cycles / ordonnanceur (cycInt.c, cycles.c, clocks_timings.c, hatari-glue.c, newcpu.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.transitionForceWprt()** (4 connections) — `src/io/Fdc.hpp`
- **1. Bus & mémoire (ioMem.c, cpu/memory.c, stMemory.c)** (4 connections) — `docs/HATARI_MAPPING.md`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- *... and 43 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (34 shared connections)
- [Community 103](Community_103.md) (21 shared connections)
- [Community 276](Community_276.md) (15 shared connections)
- [Community 14](Community_14.md) (9 shared connections)
- [Community 548](Community_548.md) (8 shared connections)
- [Community 306](Community_306.md) (6 shared connections)
- [Community 212](Community_212.md) (5 shared connections)
- [Community 650](Community_650.md) (5 shared connections)
- [Community 37](Community_37.md) (4 shared connections)
- [Community 460](Community_460.md) (3 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 117](Community_117.md) (3 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 110 (41%)
- INFERRED: 159 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*