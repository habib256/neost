# Community 114

> 82 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (26 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.armIndex()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.falconScsiDma()** (3 connections) — `src/io/Fdc.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- *... and 57 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (28 shared connections)
- [Community 467](Community_467.md) (10 shared connections)
- [Community 306](Community_306.md) (9 shared connections)
- [Community 39](Community_39.md) (7 shared connections)
- [Community 191](Community_191.md) (6 shared connections)
- [Community 460](Community_460.md) (5 shared connections)
- [Community 287](Community_287.md) (5 shared connections)
- [Community 228](Community_228.md) (5 shared connections)
- [Community 168](Community_168.md) (5 shared connections)
- [Community 149](Community_149.md) (5 shared connections)
- [Community 276](Community_276.md) (5 shared connections)
- [Community 128](Community_128.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 115 (38%)
- INFERRED: 190 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*