# Community 363

> 97 nodes

## Key Concepts

- **.write8()** (92 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (26 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **Rig** (23 connections) — `tests/ipf_image_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.reg()** (7 connections) — `tests/ipf_image_logic.cpp`
- **.dma()** (7 connections) — `tests/ipf_image_logic.cpp`
- **.mode()** (6 connections) — `tests/ipf_image_logic.cpp`
- **.data()** (6 connections) — `tests/ipf_image_logic.cpp`
- **.reg()** (6 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.writeSector()** (5 connections) — `tests/ipf_image_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.readSector()** (4 connections) — `tests/ipf_image_logic.cpp`
- **.mode()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.prepare()** (4 connections) — `tests/fdc_acsi_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.armIndex()** (4 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.prefetchWrite()** (3 connections) — `src/io/Fdc.hpp`
- *... and 72 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (18 shared connections)
- [Community 505](Community_505.md) (11 shared connections)
- [Community 438](Community_438.md) (9 shared connections)
- [Community 756](Community_756.md) (8 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 419](Community_419.md) (5 shared connections)
- [Community 423](Community_423.md) (5 shared connections)
- [Community 447](Community_447.md) (5 shared connections)
- [Community 314](Community_314.md) (5 shared connections)
- [Community 405](Community_405.md) (5 shared connections)
- [Community 185](Community_185.md) (5 shared connections)
- [Community 319](Community_319.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/SILICIUM_MESURES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/ipf_image_logic.cpp`

## Audit Trail

- EXTRACTED: 143 (45%)
- INFERRED: 176 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*