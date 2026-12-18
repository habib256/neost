# Community 314

> 33 nodes

## Key Concepts

- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (4 connections) — `docs/FX68K_BENCH.md`
- **.mode()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.data()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.address()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.command()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.busy()** (3 connections) — `tests/fdc_register_logic.cpp`
- **La sélection de lecteur du PSG atteint enfin le FDC (`D-PSG`) (2026-08-25)** (3 connections) — `CHANGELOG.md`
- **.indexState()** (2 connections) — `src/io/Fdc.hpp`
- **.dmaStatus()** (2 connections) — `tests/fdc_register_logic.cpp`
- **Bug hunt : les 67 disques du dépôt passés au headless (2026-08-25)** (2 connections) — `CHANGELOG.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Scheduler** (1 connections)
- **Bus** (1 connections)
- **Fdc** (1 connections)
- **Mfp** (1 connections)
- *... and 8 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (21 shared connections)
- [Community 382](Community_382.md) (9 shared connections)
- [Community 592](Community_592.md) (7 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 481](Community_481.md) (4 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 175](Community_175.md) (2 shared connections)
- [Community 499](Community_499.md) (2 shared connections)
- [Community 287](Community_287.md) (2 shared connections)
- [Community 628](Community_628.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 47 (32%)
- INFERRED: 100 (68%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*