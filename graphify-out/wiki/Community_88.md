# Community 88

> 96 nodes

## Key Concepts

- **.write8()** (88 connections) — `src/io/Fdc.hpp`
- **.read8()** (63 connections) — `src/io/Fdc.hpp`
- **Rig** (26 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (6 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.armIndex()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.falconScsiDma()** (3 connections) — `src/io/Fdc.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- **.mode()** (3 connections) — `tests/fdc_register_logic.cpp`
- *... and 71 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (19 shared connections)
- [Community 39](Community_39.md) (13 shared connections)
- [Community 627](Community_627.md) (12 shared connections)
- [Community 36](Community_36.md) (10 shared connections)
- [Community 553](Community_553.md) (5 shared connections)
- [Community 301](Community_301.md) (5 shared connections)
- [Community 125](Community_125.md) (5 shared connections)
- [Community 233](Community_233.md) (5 shared connections)
- [Community 178](Community_178.md) (5 shared connections)
- [Community 128](Community_128.md) (5 shared connections)
- [Community 194](Community_194.md) (5 shared connections)
- [Community 123](Community_123.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 131 (42%)
- INFERRED: 180 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*