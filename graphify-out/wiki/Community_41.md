# Community 41

> 42 nodes

## Key Concepts

- **TtScsi** (43 connections) — `src/io/TtScsi.hpp`
- **.diskRollback()** (16 connections) — `src/core/Machine.hpp`
- **.disks()** (12 connections) — `src/io/FalconIde.hpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **.acsi()** (11 connections) — `src/io/Fdc.hpp`
- **.mount()** (11 connections) — `src/io/TtScsi.hpp`
- **applyDrives()** (11 connections) — `src/android/main_android.cpp`
- **DiskKeep** (10 connections) — `src/core/Machine.hpp`
- **.diskRestore()** (10 connections) — `src/core/Machine.hpp`
- **.setDiskUndo()** (10 connections) — `src/core/Machine.hpp`
- **.device()** (10 connections) — `src/io/Isp1160.hpp`
- **.cdRomId()** (10 connections) — `src/io/Ncr5380.hpp`
- **Machine::diskUndoMark()** (8 connections) — `src/core/Machine.cpp`
- **DiskMark** (6 connections) — `src/core/Machine.hpp`
- **.writeStateBases()** (6 connections) — `src/core/Machine.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **Machine::stateBasesBytes()** (6 connections) — `src/core/Machine.cpp`
- **Ncr5380::unmount()** (6 connections) — `src/io/Ncr5380.cpp`
- **.unmount()** (6 connections) — `src/io/TtScsi.hpp`
- **.disconnectScsiCdRom()** (5 connections) — `src/core/Machine.hpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **.writeProtected()** (2 connections) — `src/io/GemdosHd.hpp`
- **.dmaControlReg()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaCount()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaPointer()** (2 connections) — `src/io/TtScsi.hpp`
- *... and 17 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (26 shared connections)
- [Community 4](Community_4.md) (9 shared connections)
- [Community 292](Community_292.md) (6 shared connections)
- [Community 548](Community_548.md) (6 shared connections)
- [Community 428](Community_428.md) (5 shared connections)
- [Community 76](Community_76.md) (5 shared connections)
- [Community 228](Community_228.md) (5 shared connections)
- [Community 61](Community_61.md) (5 shared connections)
- [Community 247](Community_247.md) (4 shared connections)
- [Community 103](Community_103.md) (4 shared connections)
- [Community 371](Community_371.md) (4 shared connections)
- [Community 14](Community_14.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/android/main_android.cpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Isp1160.hpp`
- `src/io/Ncr5380.cpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 81 (45%)
- INFERRED: 99 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*