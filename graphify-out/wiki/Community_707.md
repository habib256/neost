# Community 707

> 140 nodes

## Key Concepts

- **.liveNow()** (103 connections) — `src/core/Scheduler.hpp`
- **.schedule()** (60 connections) — `src/core/Scheduler.hpp`
- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (52 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (50 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **.firingDue()** (24 connections) — `src/core/Scheduler.hpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **.setXsint()** (14 connections) — `src/core/DmaSound.hpp`
- **testBlitterRmw()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- **Rig** (12 connections) — `tests/ikbd_sci_reset_logic.cpp`
- **Interruptions (MFP 68901)** (12 connections) — `docs/IMPLEMENTED.md`
- **Rig** (11 connections) — `tests/dmasound_microwire_timing_logic.cpp`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **Rig** (9 connections) — `tests/mfp_internal_loopback_logic.cpp`
- **.setJoystick()** (9 connections) — `src/io/Ikbd.hpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **Machine::onTbiEdge()** (9 connections) — `src/core/Machine.cpp`
- **Rig** (8 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- *... and 115 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (74 shared connections)
- [Community 10](Community_10.md) (42 shared connections)
- [Community 292](Community_292.md) (41 shared connections)
- [Community 13](Community_13.md) (28 shared connections)
- [Community 593](Community_593.md) (25 shared connections)
- [Community 85](Community_85.md) (23 shared connections)
- [Community 24](Community_24.md) (21 shared connections)
- [Community 764](Community_764.md) (20 shared connections)
- [Community 117](Community_117.md) (19 shared connections)
- [Community 71](Community_71.md) (17 shared connections)
- [Community 25](Community_25.md) (15 shared connections)
- [Community 222](Community_222.md) (14 shared connections)

## Source Files

- `docs/CASE_STUDIES.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/io/FalconIde.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`
- `src/io/Mfp.cpp`

## Audit Trail

- EXTRACTED: 285 (39%)
- INFERRED: 444 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*