# Community 195

> 94 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_written_marks_logic.cpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_written_marks_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.dma()** (5 connections) — `tests/fdc_written_marks_logic.cpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.mode()** (4 connections) — `tests/fdc_written_marks_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_transfer_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_written_marks_logic.cpp`
- **.command()** (4 connections) — `tests/fdc_written_marks_logic.cpp`
- **.setDriveEnabled()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- *... and 69 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (33 shared connections)
- [Community 214](Community_214.md) (19 shared connections)
- [Community 481](Community_481.md) (5 shared connections)
- [Community 248](Community_248.md) (5 shared connections)
- [Community 262](Community_262.md) (5 shared connections)
- [Community 241](Community_241.md) (5 shared connections)
- [Community 228](Community_228.md) (5 shared connections)
- [Community 158](Community_158.md) (5 shared connections)
- [Community 287](Community_287.md) (5 shared connections)
- [Community 186](Community_186.md) (5 shared connections)
- [Community 377](Community_377.md) (5 shared connections)
- [Community 169](Community_169.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Cpu68k.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`
- `tests/fdc_written_marks_logic.cpp`

## Audit Trail

- EXTRACTED: 132 (42%)
- INFERRED: 185 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*