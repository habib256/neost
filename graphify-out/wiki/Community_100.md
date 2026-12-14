# Community 100

> 81 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_written_marks_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (6 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_written_marks_logic.cpp`
- **.dma()** (5 connections) — `tests/fdc_written_marks_logic.cpp`
- **.setDriveEnabled()** (5 connections) — `src/io/Fdc.hpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.transitionForceWprt()** (4 connections) — `src/io/Fdc.hpp`
- **.readReg()** (4 connections) — `src/io/Ncr5380.hpp`
- **.mode()** (4 connections) — `tests/fdc_written_marks_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_written_marks_logic.cpp`
- **.command()** (4 connections) — `tests/fdc_written_marks_logic.cpp`
- *... and 56 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (22 shared connections)
- [Community 174](Community_174.md) (15 shared connections)
- [Community 451](Community_451.md) (9 shared connections)
- [Community 472](Community_472.md) (6 shared connections)
- [Community 103](Community_103.md) (6 shared connections)
- [Community 405](Community_405.md) (5 shared connections)
- [Community 273](Community_273.md) (5 shared connections)
- [Community 474](Community_474.md) (5 shared connections)
- [Community 241](Community_241.md) (5 shared connections)
- [Community 197](Community_197.md) (5 shared connections)
- [Community 142](Community_142.md) (5 shared connections)
- [Community 299](Community_299.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_written_marks_logic.cpp`

## Audit Trail

- EXTRACTED: 117 (39%)
- INFERRED: 186 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*