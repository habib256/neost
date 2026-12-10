# Community 689

> 33 nodes

## Key Concepts

- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **.onVbl()** (5 connections) — `src/core/Machine.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.sectorsCountView()** (4 connections) — `src/io/StxImage.hpp`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (4 connections) — `docs/FX68K_BENCH.md`
- **1. Bus & mémoire (ioMem.c, cpu/memory.c, stMemory.c)** (4 connections) — `docs/HATARI_MAPPING.md`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- **.updateReadAddress()** (3 connections) — `src/io/Fdc.hpp`
- **.updateWriteSectors()** (3 connections) — `src/io/Fdc.hpp`
- **.updateWriteTrack()** (3 connections) — `src/io/Fdc.hpp`
- **.writeTrackBuffer()** (3 connections) — `src/io/Fdc.hpp`
- **.updateReadSectors()** (2 connections) — `src/io/Fdc.hpp`
- **.updateReadTrack()** (2 connections) — `src/io/Fdc.hpp`
- *... and 8 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (35 shared connections)
- [Community 114](Community_114.md) (9 shared connections)
- [Community 117](Community_117.md) (7 shared connections)
- [Community 37](Community_37.md) (6 shared connections)
- [Community 23](Community_23.md) (3 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 416](Community_416.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 303](Community_303.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 91](Community_91.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 64 (46%)
- INFERRED: 74 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*