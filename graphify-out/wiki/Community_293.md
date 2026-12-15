# Community 293

> 84 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (26 connections) — `tests/fdc_selection_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (6 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/fdc_selection_logic.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_selection_logic.cpp`
- **.setDriveEnabled()** (5 connections) — `src/io/Fdc.hpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.readReg()** (4 connections) — `src/io/Ncr5380.hpp`
- **.mode()** (4 connections) — `tests/fdc_selection_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_selection_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- **.armIndex()** (4 connections) — `tests/fdc_selection_logic.cpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- *... and 59 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (22 shared connections)
- [Community 230](Community_230.md) (18 shared connections)
- [Community 52](Community_52.md) (13 shared connections)
- [Community 14](Community_14.md) (8 shared connections)
- [Community 241](Community_241.md) (6 shared connections)
- [Community 382](Community_382.md) (5 shared connections)
- [Community 392](Community_392.md) (5 shared connections)
- [Community 143](Community_143.md) (5 shared connections)
- [Community 353](Community_353.md) (5 shared connections)
- [Community 142](Community_142.md) (5 shared connections)
- [Community 169](Community_169.md) (5 shared connections)
- [Community 363](Community_363.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_selection_logic.cpp`

## Audit Trail

- EXTRACTED: 119 (39%)
- INFERRED: 189 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*