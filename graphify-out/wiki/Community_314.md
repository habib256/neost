# Community 314

> 47 nodes

## Key Concepts

- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.registerWait()** (7 connections) — `src/io/Fdc.hpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.transitionForceWprt()** (4 connections) — `src/io/Fdc.hpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.setDriveEnabled()** (4 connections) — `src/io/Fdc.hpp`
- **.fdcClearIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.mode()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.data()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.address()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.data()** (3 connections) — `tests/acsi_write_destination_logic.cpp`
- **.command()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.busy()** (3 connections) — `tests/fdc_register_logic.cpp`
- **.ack()** (3 connections) — `tests/acsi_write_destination_logic.cpp`
- **.indexState()** (2 connections) — `src/io/Fdc.hpp`
- **.advance()** (2 connections) — `tests/acsi_write_destination_logic.cpp`
- **.start()** (2 connections) — `tests/acsi_write_destination_logic.cpp`
- **.irq()** (2 connections) — `tests/acsi_write_destination_logic.cpp`
- **.dmaStatus()** (2 connections) — `tests/fdc_register_logic.cpp`
- **.address()** (2 connections) — `tests/acsi_write_destination_logic.cpp`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 22 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (22 shared connections)
- [Community 382](Community_382.md) (11 shared connections)
- [Community 592](Community_592.md) (4 shared connections)
- [Community 419](Community_419.md) (3 shared connections)
- [Community 268](Community_268.md) (3 shared connections)
- [Community 405](Community_405.md) (2 shared connections)
- [Community 481](Community_481.md) (2 shared connections)
- [Community 499](Community_499.md) (2 shared connections)
- [Community 287](Community_287.md) (2 shared connections)
- [Community 359](Community_359.md) (2 shared connections)
- [Community 143](Community_143.md) (2 shared connections)
- [Community 353](Community_353.md) (2 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 63 (42%)
- INFERRED: 87 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*