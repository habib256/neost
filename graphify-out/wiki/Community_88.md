# Community 88

> 100 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (21 connections) — `tests/fdc_mount_guard_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.rdStePads()** (5 connections) — `src/core/Bus.hpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.wrStePads()** (5 connections) — `src/core/Bus.hpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.data()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.cmd()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **Bus errors et décodage IO** (5 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- *... and 75 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (26 shared connections)
- [Community 243](Community_243.md) (11 shared connections)
- [Community 627](Community_627.md) (9 shared connections)
- [Community 39](Community_39.md) (8 shared connections)
- [Community 553](Community_553.md) (7 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 548](Community_548.md) (5 shared connections)
- [Community 241](Community_241.md) (5 shared connections)
- [Community 176](Community_176.md) (5 shared connections)
- [Community 168](Community_168.md) (5 shared connections)
- [Community 233](Community_233.md) (5 shared connections)
- [Community 178](Community_178.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 145 (43%)
- INFERRED: 192 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*