# Community 228

> 62 nodes

## Key Concepts

- **.write8()** (90 connections) — `src/io/Fdc.hpp`
- **FdcRig** (22 connections) — `tests/fuzz_diskimage.cpp`
- **Rig** (22 connections) — `tests/acsi_transfer_logic.cpp`
- **Rig** (22 connections) — `tests/acsi_write_destination_logic.cpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.data()** (6 connections) — `tests/fuzz_diskimage.cpp`
- **.wrFdc()** (5 connections) — `src/core/Bus.hpp`
- **.mode()** (5 connections) — `tests/fuzz_diskimage.cpp`
- **.mode()** (5 connections) — `tests/acsi_transfer_logic.cpp`
- **.mode()** (5 connections) — `tests/acsi_write_destination_logic.cpp`
- **.reg()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.dma()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.cmd()** (4 connections) — `tests/fuzz_diskimage.cpp`
- **.prepare()** (4 connections) — `tests/acsi_transfer_logic.cpp`
- **.prepare()** (4 connections) — `tests/acsi_write_destination_logic.cpp`
- **.falconScsiDma()** (3 connections) — `src/io/Fdc.hpp`
- **.data()** (3 connections) — `tests/acsi_transfer_logic.cpp`
- **.data()** (3 connections) — `tests/acsi_write_destination_logic.cpp`
- **.ack()** (3 connections) — `tests/acsi_transfer_logic.cpp`
- **.ack()** (3 connections) — `tests/acsi_write_destination_logic.cpp`
- **.select()** (2 connections) — `tests/fuzz_diskimage.cpp`
- **.advance()** (2 connections) — `tests/acsi_transfer_logic.cpp`
- **.advance()** (2 connections) — `tests/acsi_write_destination_logic.cpp`
- **.start()** (2 connections) — `tests/acsi_transfer_logic.cpp`
- **.start()** (2 connections) — `tests/acsi_write_destination_logic.cpp`
- *... and 37 more nodes in this community*

## Relationships

- [Community 114](Community_114.md) (14 shared connections)
- [Community 467](Community_467.md) (7 shared connections)
- [Community 334](Community_334.md) (7 shared connections)
- [Community 12](Community_12.md) (7 shared connections)
- [Community 122](Community_122.md) (3 shared connections)
- [Community 247](Community_247.md) (3 shared connections)
- [Community 194](Community_194.md) (3 shared connections)
- [Community 168](Community_168.md) (3 shared connections)
- [Community 149](Community_149.md) (3 shared connections)
- [Community 299](Community_299.md) (3 shared connections)
- [Community 276](Community_276.md) (3 shared connections)
- [Community 128](Community_128.md) (3 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fuzz_diskimage.cpp`

## Audit Trail

- EXTRACTED: 90 (47%)
- INFERRED: 102 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*