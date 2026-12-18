# Community 382

> 124 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_track_id_location_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdStePads()** (7 connections) — `src/core/Bus.hpp`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.wrStePads()** (5 connections) — `src/core/Bus.hpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_track_id_location_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_track_id_location_logic.cpp`
- **Bus errors et décodage IO** (5 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_track_id_location_logic.cpp`
- *... and 99 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (20 shared connections)
- [Community 797](Community_797.md) (13 shared connections)
- [Community 592](Community_592.md) (13 shared connections)
- [Community 175](Community_175.md) (7 shared connections)
- [Community 49](Community_49.md) (6 shared connections)
- [Community 405](Community_405.md) (5 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 241](Community_241.md) (5 shared connections)
- [Community 143](Community_143.md) (5 shared connections)
- [Community 353](Community_353.md) (5 shared connections)
- [Community 142](Community_142.md) (5 shared connections)
- [Community 510](Community_510.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_track_id_location_logic.cpp`

## Audit Trail

- EXTRACTED: 171 (47%)
- INFERRED: 196 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*