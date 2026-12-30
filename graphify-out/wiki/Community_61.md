# Community 61

> 48 nodes

## Key Concepts

- **TtScsi** (43 connections) — `src/io/TtScsi.hpp`
- **.mouseEvent()** (23 connections) — `src/core/Machine.hpp`
- **.keyEvent()** (19 connections) — `src/core/Machine.hpp`
- **.diskRollback()** (16 connections) — `src/core/Machine.hpp`
- **.applyHostInput()** (12 connections) — `src/core/Machine.hpp`
- **.disks()** (12 connections) — `src/io/FalconIde.hpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.acsi()** (11 connections) — `src/io/Fdc.hpp`
- **DiskKeep** (10 connections) — `src/core/Machine.hpp`
- **.desktopMouseMove()** (10 connections) — `src/core/Machine.hpp`
- **.diskRestore()** (10 connections) — `src/core/Machine.hpp`
- **.setDiskUndo()** (10 connections) — `src/core/Machine.hpp`
- **.device()** (10 connections) — `src/io/Isp1160.hpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **Machine::diskUndoMark()** (8 connections) — `src/core/Machine.cpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **kioskPageKeys()** (7 connections) — `src/gui/AppLoop.cpp`
- **inputTap_** (7 connections) — `src/core/Machine.hpp`
- **DiskMark** (6 connections) — `src/core/Machine.hpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **.writeStateBases()** (6 connections) — `src/core/Machine.hpp`
- **.setStePadInput()** (6 connections) — `src/core/Bus.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **Machine::stateBasesBytes()** (6 connections) — `src/core/Machine.cpp`
- **finishInputs()** (6 connections) — `src/gui/AppLoop.cpp`
- *... and 23 more nodes in this community*

## Relationships

- [Community 49](Community_49.md) (23 shared connections)
- [Community 10](Community_10.md) (22 shared connections)
- [Community 541](Community_541.md) (12 shared connections)
- [Community 428](Community_428.md) (9 shared connections)
- [Community 228](Community_228.md) (8 shared connections)
- [Community 418](Community_418.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 171](Community_171.md) (5 shared connections)
- [Community 242](Community_242.md) (5 shared connections)
- [Community 357](Community_357.md) (5 shared connections)
- [Community 67](Community_67.md) (4 shared connections)
- [Community 371](Community_371.md) (4 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/gui/AppLoop.cpp`
- `src/gui/KioskMenu.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/Isp1160.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 108 (43%)
- INFERRED: 141 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*