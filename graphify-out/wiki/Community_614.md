# Community 614

> 44 nodes

## Key Concepts

- **machineIsSte()** (31 connections) — `src/core/MachineType.hpp`
- **Machine::onHbl()** (24 connections) — `src/core/Machine.cpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **.wakestate()** (15 connections) — `src/core/Shifter.hpp`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- **.setSecondCycles()** (12 connections) — `src/io/Rtc.hpp`
- **.lineStartAt_()** (9 connections) — `src/core/Machine.hpp`
- **Machine::beginFrame_()** (8 connections) — `src/core/Machine.cpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.videlGrid()** (8 connections) — `src/core/Shifter.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- **machineHasWakeState()** (7 connections) — `src/core/MachineType.hpp`
- **Cœur & boot** (7 connections) — `docs/IMPLEMENTED.md`
- **.syncDsp()** (6 connections) — `src/core/Machine.hpp`
- **Shifter::timerBPosForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **timing()** (6 connections) — `src/core/VideoGlue.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **Blitter** (5 connections) — `docs/IMPLEMENTED.md`
- *... and 19 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (30 shared connections)
- [Community 6](Community_6.md) (19 shared connections)
- [Community 5](Community_5.md) (14 shared connections)
- [Community 20](Community_20.md) (13 shared connections)
- [Community 242](Community_242.md) (9 shared connections)
- [Community 27](Community_27.md) (8 shared connections)
- [Community 24](Community_24.md) (7 shared connections)
- [Community 46](Community_46.md) (7 shared connections)
- [Community 290](Community_290.md) (5 shared connections)
- [Community 116](Community_116.md) (5 shared connections)
- [Community 360](Community_360.md) (4 shared connections)
- [Community 86](Community_86.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `extern/moira/Moira/Moira.h`
- `src/core/Cpu68k.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterMixed.cpp`
- `src/core/VideoGlue.cpp`
- `src/core/VideoGlue.hpp`
- `src/io/Rtc.hpp`
- `tests/falcon_nvram_logic.cpp`

## Audit Trail

- EXTRACTED: 101 (38%)
- INFERRED: 162 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*