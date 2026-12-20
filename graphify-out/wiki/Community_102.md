# Community 102

> 39 nodes

## Key Concepts

- **TtScsi** (45 connections) — `src/io/TtScsi.hpp`
- **.mount()** (12 connections) — `src/io/TtScsi.hpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.serializeIdentity()** (10 connections) — `src/io/Ncr5380.hpp`
- **.cdRomId()** (10 connections) — `src/io/Ncr5380.hpp`
- **.serializeIdentity()** (9 connections) — `src/io/FalconIde.hpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.imageFingerprint()** (7 connections) — `src/io/Acsi.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.isCdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **.serializeIdentity()** (6 connections) — `src/io/TtScsi.hpp`
- **.reset()** (5 connections) — `src/io/TtScsi.hpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **Bus** (4 connections)
- **.writeOverlay()** (3 connections) — `src/io/Acsi.hpp`
- **.acsiImageFingerprint()** (3 connections) — `src/io/Fdc.hpp`
- **.audioActive()** (2 connections) — `src/io/CdRom.hpp`
- **.imageFingerprint()** (2 connections) — `src/io/FalconIde.hpp`
- *... and 14 more nodes in this community*

## Relationships

- [Community 541](Community_541.md) (21 shared connections)
- [Community 10](Community_10.md) (19 shared connections)
- [Community 548](Community_548.md) (11 shared connections)
- [Community 405](Community_405.md) (7 shared connections)
- [Community 64](Community_64.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 226](Community_226.md) (5 shared connections)
- [Community 53](Community_53.md) (4 shared connections)
- [Community 678](Community_678.md) (3 shared connections)
- [Community 76](Community_76.md) (3 shared connections)
- [Community 85](Community_85.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/io/Acsi.hpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 78 (45%)
- INFERRED: 94 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*