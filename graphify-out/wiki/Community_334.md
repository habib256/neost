# Community 334

> 50 nodes

## Key Concepts

- **TtScsi** (45 connections) — `src/io/TtScsi.hpp`
- **.diskRollback()** (16 connections) — `src/core/Machine.hpp`
- **.disks()** (12 connections) — `src/io/FalconIde.hpp`
- **.mount()** (12 connections) — `src/io/TtScsi.hpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.acsi()** (11 connections) — `src/io/Fdc.hpp`
- **applyDrives()** (11 connections) — `src/android/main_android.cpp`
- **DiskKeep** (10 connections) — `src/core/Machine.hpp`
- **.diskRestore()** (10 connections) — `src/core/Machine.hpp`
- **.setDiskUndo()** (10 connections) — `src/core/Machine.hpp`
- **.device()** (10 connections) — `src/io/Isp1160.hpp`
- **.cdRomId()** (10 connections) — `src/io/Ncr5380.hpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **Machine::diskUndoMark()** (8 connections) — `src/core/Machine.cpp`
- **.hostJournalSettle()** (7 connections) — `src/io/GemdosHd.hpp`
- **.isCdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.unmount()** (7 connections) — `src/io/TtScsi.hpp`
- **DiskMark** (6 connections) — `src/core/Machine.hpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **.writeStateBases()** (6 connections) — `src/core/Machine.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **Machine::stateBasesBytes()** (6 connections) — `src/core/Machine.cpp`
- **.hostJournalRollback()** (5 connections) — `src/io/GemdosHd.hpp`
- **.reset()** (5 connections) — `src/io/TtScsi.hpp`
- *... and 25 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (13 shared connections)
- [Community 154](Community_154.md) (13 shared connections)
- [Community 49](Community_49.md) (11 shared connections)
- [Community 76](Community_76.md) (10 shared connections)
- [Community 371](Community_371.md) (7 shared connections)
- [Community 292](Community_292.md) (6 shared connections)
- [Community 64](Community_64.md) (6 shared connections)
- [Community 206](Community_206.md) (5 shared connections)
- [Community 228](Community_228.md) (5 shared connections)
- [Community 609](Community_609.md) (4 shared connections)
- [Community 428](Community_428.md) (4 shared connections)
- [Community 17](Community_17.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/android/main_android.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Isp1160.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 99 (46%)
- INFERRED: 114 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*