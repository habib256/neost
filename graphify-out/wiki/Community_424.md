# Community 424

> 81 nodes

## Key Concepts

- **.liveNow()** (102 connections) — `src/core/Scheduler.hpp`
- **.schedule()** (58 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (51 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (50 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (19 connections) — `DEV.md`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **.setXsint()** (14 connections) — `src/core/DmaSound.hpp`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- **.onHbl()** (11 connections) — `src/core/Machine.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.reset()** (10 connections) — `src/io/MidiAcia.hpp`
- **Rig** (9 connections) — `tests/mfp_internal_loopback_logic.cpp`
- **.reset()** (9 connections) — `src/core/DmaSound.hpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **Machine::onTbiEdge()** (9 connections) — `src/core/Machine.cpp`
- **.syncDsp()** (8 connections) — `src/core/Machine.hpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **Machine::beginFrame_()** (8 connections) — `src/core/Machine.cpp`
- *... and 56 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (68 shared connections)
- [Community 10](Community_10.md) (53 shared connections)
- [Community 7](Community_7.md) (39 shared connections)
- [Community 13](Community_13.md) (31 shared connections)
- [Community 5](Community_5.md) (28 shared connections)
- [Community 592](Community_592.md) (28 shared connections)
- [Community 85](Community_85.md) (19 shared connections)
- [Community 71](Community_71.md) (14 shared connections)
- [Community 95](Community_95.md) (14 shared connections)
- [Community 25](Community_25.md) (14 shared connections)
- [Community 797](Community_797.md) (12 shared connections)
- [Community 27](Community_27.md) (11 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CASE_STUDIES.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `docs/MOIRA_WINUAE_CONVERGENCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/FalconTrace.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.cpp`

## Audit Trail

- EXTRACTED: 182 (29%)
- INFERRED: 446 (71%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*