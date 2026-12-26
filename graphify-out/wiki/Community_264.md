# Community 264

> 158 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **.read8()** (64 connections) — `src/io/Fdc.hpp`
- **Rig** (27 connections) — `tests/stx_read_address_crc_logic.cpp`
- **Rig** (26 connections) — `tests/fdc_live_media_logic.cpp`
- **FdcRig** (22 connections) — `tests/fuzz_diskimage.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/fdc_acsi_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.data()** (6 connections) — `tests/fuzz_diskimage.cpp`
- **.reg()** (6 connections) — `tests/fdc_live_media_logic.cpp`
- **.reg()** (6 connections) — `tests/stx_read_address_crc_logic.cpp`
- **.mode()** (5 connections) — `tests/fuzz_diskimage.cpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/fdc_acsi_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_live_media_logic.cpp`
- **.read()** (5 connections) — `tests/stx_read_address_crc_logic.cpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.reg()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.dma()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.cmd()** (4 connections) — `tests/fuzz_diskimage.cpp`
- *... and 133 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (26 shared connections)
- [Community 593](Community_593.md) (21 shared connections)
- [Community 661](Community_661.md) (14 shared connections)
- [Community 71](Community_71.md) (8 shared connections)
- [Community 899](Community_899.md) (6 shared connections)
- [Community 103](Community_103.md) (5 shared connections)
- [Community 363](Community_363.md) (5 shared connections)
- [Community 242](Community_242.md) (5 shared connections)
- [Community 127](Community_127.md) (5 shared connections)
- [Community 256](Community_256.md) (5 shared connections)
- [Community 241](Community_241.md) (5 shared connections)
- [Community 509](Community_509.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_live_media_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fuzz_diskimage.cpp`
- `tests/stx_read_address_crc_logic.cpp`

## Audit Trail

- EXTRACTED: 221 (55%)
- INFERRED: 183 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*