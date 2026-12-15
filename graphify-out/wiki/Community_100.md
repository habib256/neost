# Community 100

> 95 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (22 connections) — `tests/stx_data_crc_write_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.refreshDriveSide()** (6 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.command()** (5 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.applyFastFdc()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.data()** (4 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_transfer_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.finish()** (4 connections) — `tests/stx_data_crc_write_logic.cpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- *... and 70 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (19 shared connections)
- [Community 670](Community_670.md) (10 shared connections)
- [Community 472](Community_472.md) (9 shared connections)
- [Community 174](Community_174.md) (9 shared connections)
- [Community 140](Community_140.md) (9 shared connections)
- [Community 499](Community_499.md) (7 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 558](Community_558.md) (5 shared connections)
- [Community 353](Community_353.md) (5 shared connections)
- [Community 241](Community_241.md) (5 shared connections)
- [Community 197](Community_197.md) (5 shared connections)
- [Community 142](Community_142.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/stx_data_crc_write_logic.cpp`

## Audit Trail

- EXTRACTED: 134 (42%)
- INFERRED: 187 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*