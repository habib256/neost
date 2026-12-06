# Community 10

> 288 nodes

## Key Concepts

- **Machine** (340 connections) — `src/core/Machine.hpp`
- **Machine.cpp** (99 connections) — `src/core/Machine.cpp`
- **.restartLostSession_()** (36 connections) — `src/core/Machine.hpp`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **.loadStateBody_()** (22 connections) — `src/core/Machine.hpp`
- **.saveStateWithMedia()** (22 connections) — `src/core/Machine.hpp`
- **.stateMatchesSession_()** (22 connections) — `src/core/Machine.hpp`
- **Machine::onHbl()** (20 connections) — `src/core/Machine.cpp`
- **.loadStateWithMedia()** (19 connections) — `src/core/Machine.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **.parkedInInstruction()** (18 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (17 connections) — `DEV.md`
- **.loadState()** (16 connections) — `src/core/Machine.hpp`
- **.saveState()** (16 connections) — `src/core/Machine.hpp`
- **size_t** (14 connections)
- **.adjustMachineForTos()** (13 connections) — `src/core/Machine.hpp`
- **.ttRtc()** (13 connections) — `src/core/Bus.hpp`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- **SessionConfig** (12 connections) — `src/core/Machine.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **.appendState_()** (11 connections) — `src/core/Machine.hpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **stateCrc32()** (11 connections) — `src/core/Machine.cpp`
- *... and 263 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (60 shared connections)
- [Community 116](Community_116.md) (51 shared connections)
- [Community 67](Community_67.md) (37 shared connections)
- [Community 214](Community_214.md) (28 shared connections)
- [Community 91](Community_91.md) (26 shared connections)
- [Community 27](Community_27.md) (23 shared connections)
- [Community 39](Community_39.md) (22 shared connections)
- [Community 234](Community_234.md) (14 shared connections)
- [Community 40](Community_40.md) (13 shared connections)
- [Community 150](Community_150.md) (12 shared connections)
- [Community 100](Community_100.md) (12 shared connections)
- [Community 5](Community_5.md) (12 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/TEST_SOFTWARE.md`
- `docs/TT_BRINGUP.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/EmuFiber.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/core/StateArchive.hpp`
- `src/core/VideoGlue.cpp`
- `src/core/YM2149.hpp`

## Audit Trail

- EXTRACTED: 632 (59%)
- INFERRED: 443 (41%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*