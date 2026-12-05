# Community 80

> 82 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (26 connections) — `tests/fdc_live_media_logic.cpp`
- **Rig** (23 connections) — `tests/fdc_written_marks_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/fdc_live_media_logic.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.reg()** (5 connections) — `tests/fdc_written_marks_logic.cpp`
- **.dma()** (5 connections) — `tests/fdc_written_marks_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_live_media_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_live_media_logic.cpp`
- **.mode()** (4 connections) — `tests/fdc_written_marks_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_live_media_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_written_marks_logic.cpp`
- **.command()** (4 connections) — `tests/fdc_written_marks_logic.cpp`
- **.armIndex()** (4 connections) — `tests/fdc_live_media_logic.cpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.falconScsiDma()** (3 connections) — `src/io/Fdc.hpp`
- *... and 57 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (30 shared connections)
- [Community 142](Community_142.md) (10 shared connections)
- [Community 397](Community_397.md) (5 shared connections)
- [Community 122](Community_122.md) (5 shared connections)
- [Community 96](Community_96.md) (5 shared connections)
- [Community 97](Community_97.md) (5 shared connections)
- [Community 168](Community_168.md) (5 shared connections)
- [Community 79](Community_79.md) (5 shared connections)
- [Community 46](Community_46.md) (5 shared connections)
- [Community 86](Community_86.md) (5 shared connections)
- [Community 81](Community_81.md) (5 shared connections)
- [Community 94](Community_94.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/fdc_live_media_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_written_marks_logic.cpp`

## Audit Trail

- EXTRACTED: 117 (38%)
- INFERRED: 188 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*