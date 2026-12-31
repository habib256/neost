# Community 423

> 56 nodes

## Key Concepts

- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.billDmaCycles()** (11 connections) — `src/io/Fdc.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- **.mode()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.data()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.address()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.data()** (3 connections) — `tests/acsi_write_destination_logic.cpp`
- **.command()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.busy()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.ack()** (3 connections) — `tests/acsi_write_destination_logic.cpp`
- **La sélection de lecteur du PSG atteint enfin le FDC (`D-PSG`) (2026-08-25)** (3 connections) — `CHANGELOG.md`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (3 connections) — `docs/FX68K_BENCH.md`
- **.indexState()** (2 connections) — `src/io/Fdc.hpp`
- *... and 31 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (29 shared connections)
- [Community 363](Community_363.md) (14 shared connections)
- [Community 505](Community_505.md) (12 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 244](Community_244.md) (4 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 899](Community_899.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 438](Community_438.md) (2 shared connections)
- [Community 176](Community_176.md) (2 shared connections)
- [Community 419](Community_419.md) (2 shared connections)
- [Community 447](Community_447.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_track_id_location_logic.cpp`

## Audit Trail

- EXTRACTED: 76 (40%)
- INFERRED: 113 (60%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*