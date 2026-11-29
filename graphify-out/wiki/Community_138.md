# Community 138

> 47 nodes

## Key Concepts

- **Rig** (21 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.write8()** (20 connections) — `src/io/Fdc.hpp`
- **.read8()** (17 connections) — `src/io/Fdc.hpp`
- **FdcRig** (16 connections) — `tests/selftest_logic.cpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (8 connections) — `src/io/Fdc.hpp`
- **.ioAccessWidth()** (6 connections) — `src/core/Bus.hpp`
- **.mode()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.data()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.reg()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.cmd()** (5 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.applyFastFdc()** (4 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (4 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (4 connections) — `src/io/Fdc.hpp`
- **.transitionForceWprt()** (4 connections) — `src/io/Fdc.hpp`
- **.finish()** (4 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.dma()** (4 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.onVbl()** (4 connections) — `src/io/Fdc.hpp`
- **.fdcClearIrq()** (3 connections) — `src/io/Fdc.hpp`
- **cmdType()** (3 connections) — `src/io/Fdc.cpp`
- **.dmaStatusWord()** (2 connections) — `src/io/Fdc.hpp`
- **.indexState()** (2 connections) — `src/io/Fdc.hpp`
- **.setMode()** (2 connections) — `tests/selftest_logic.cpp`
- **.setDmaAddr()** (2 connections) — `tests/selftest_logic.cpp`
- **.irq()** (2 connections) — `tests/fdc_mount_guard_logic.cpp`
- *... and 22 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (21 shared connections)
- [Community 95](Community_95.md) (8 shared connections)
- [Community 24](Community_24.md) (5 shared connections)
- [Community 170](Community_170.md) (4 shared connections)
- [Community 386](Community_386.md) (2 shared connections)
- [Community 131](Community_131.md) (2 shared connections)
- [Community 352](Community_352.md) (2 shared connections)
- [Community 207](Community_207.md) (2 shared connections)
- [Community 176](Community_176.md) (1 shared connections)
- [Community 252](Community_252.md) (1 shared connections)
- [Community 23](Community_23.md) (1 shared connections)
- [Community 122](Community_122.md) (1 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 71 (58%)
- INFERRED: 52 (42%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*