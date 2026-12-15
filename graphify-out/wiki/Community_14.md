# Community 14

> 302 nodes

## Key Concepts

- **Bus** (347 connections) — `src/core/Bus.hpp`
- **machineHas68030()** (47 connections) — `src/core/MachineType.hpp`
- **machineIsSte()** (33 connections) — `src/core/MachineType.hpp`
- **.read8Slow()** (29 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (27 connections) — `src/core/Bus.hpp`
- **.videl()** (27 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (21 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.write8()** (20 connections) — `src/core/Shifter.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (17 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.busFaultN()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- *... and 277 more nodes in this community*

## Relationships

- [Community 405](Community_405.md) (98 shared connections)
- [Community 9](Community_9.md) (62 shared connections)
- [Community 27](Community_27.md) (39 shared connections)
- [Community 474](Community_474.md) (26 shared connections)
- [Community 541](Community_541.md) (22 shared connections)
- [Community 10](Community_10.md) (21 shared connections)
- [Community 5](Community_5.md) (16 shared connections)
- [Community 241](Community_241.md) (15 shared connections)
- [Community 165](Community_165.md) (14 shared connections)
- [Community 71](Community_71.md) (13 shared connections)
- [Community 81](Community_81.md) (13 shared connections)
- [Community 803](Community_803.md) (13 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/FalconTrace.hpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterMixed.cpp`
- `src/core/VideoGlue.cpp`
- `src/gui/DebugWindows.cpp`
- `src/io/MidiAcia.hpp`
- `src/io/Nova.hpp`

## Audit Trail

- EXTRACTED: 592 (52%)
- INFERRED: 548 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*