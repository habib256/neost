# Community 242

> 40 nodes

## Key Concepts

- **TtScsi** (43 connections) — `src/io/TtScsi.hpp`
- **.diskRollback()** (16 connections) — `src/core/Machine.hpp`
- **.disks()** (12 connections) — `src/io/FalconIde.hpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.acsi()** (11 connections) — `src/io/Fdc.hpp`
- **DiskKeep** (10 connections) — `src/core/Machine.hpp`
- **.diskRestore()** (10 connections) — `src/core/Machine.hpp`
- **.setDiskUndo()** (10 connections) — `src/core/Machine.hpp`
- **.device()** (10 connections) — `src/io/Isp1160.hpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **Machine::diskUndoMark()** (8 connections) — `src/core/Machine.cpp`
- **.isCdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **DiskMark** (6 connections) — `src/core/Machine.hpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **.writeStateBases()** (6 connections) — `src/core/Machine.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **Machine::stateBasesBytes()** (6 connections) — `src/core/Machine.cpp`
- **.audioActive()** (2 connections) — `src/io/CdRom.hpp`
- **.writeProtected()** (2 connections) — `src/io/GemdosHd.hpp`
- **.dmaControlReg()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaCount()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaPointer()** (2 connections) — `src/io/TtScsi.hpp`
- **TtScsi::resetDmac()** (2 connections) — `src/io/TtScsi.cpp`
- *... and 15 more nodes in this community*

## Relationships

- [Community 100](Community_100.md) (15 shared connections)
- [Community 41](Community_41.md) (12 shared connections)
- [Community 10](Community_10.md) (12 shared connections)
- [Community 228](Community_228.md) (5 shared connections)
- [Community 371](Community_371.md) (5 shared connections)
- [Community 571](Community_571.md) (4 shared connections)
- [Community 206](Community_206.md) (4 shared connections)
- [Community 64](Community_64.md) (4 shared connections)
- [Community 436](Community_436.md) (3 shared connections)
- [Community 23](Community_23.md) (3 shared connections)
- [Community 53](Community_53.md) (3 shared connections)
- [Community 787](Community_787.md) (3 shared connections)

## Source Files

- `docs/archive/CHANGELOG_0.7.md`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Isp1160.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 81 (47%)
- INFERRED: 90 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*