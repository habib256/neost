# Community 71

> 125 nodes

## Key Concepts

- **.runTo()** (109 connections) — `src/core/Scheduler.hpp`
- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **.now()** (37 connections) — `src/core/Scheduler.hpp`
- **FdcRig** (16 connections) — `tests/selftest_logic.cpp`
- **testBlitterRmw()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **BlitRig** (11 connections) — `tests/selftest_logic.cpp`
- **IkbdRig** (11 connections) — `tests/selftest_logic.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **Rig** (10 connections) — `tests/ikbd_irq_timing_logic.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **Passes d'audit et chasses aux bugs** (10 connections) — `docs/IMPLEMENTED.md`
- **DmaEvent** (9 connections) — `src/core/DmaSound.hpp`
- **Rig** (9 connections) — `tests/mfp_pulse_logic.cpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **.event()** (7 connections) — `tests/tt_sdlc_logic.cpp`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **.run()** (6 connections) — `tests/selftest_logic.cpp`
- **.finish()** (6 connections) — `tests/fdc_mount_guard_logic.cpp`
- **.finish()** (6 connections) — `tests/fuzz_diskimage.cpp`
- **.onVbl()** (6 connections) — `src/io/Fdc.hpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- *... and 100 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (52 shared connections)
- [Community 46](Community_46.md) (28 shared connections)
- [Community 44](Community_44.md) (26 shared connections)
- [Community 327](Community_327.md) (14 shared connections)
- [Community 37](Community_37.md) (12 shared connections)
- [Community 613](Community_613.md) (10 shared connections)
- [Community 13](Community_13.md) (10 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 82](Community_82.md) (8 shared connections)
- [Community 359](Community_359.md) (7 shared connections)
- [Community 213](Community_213.md) (6 shared connections)
- [Community 27](Community_27.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Fdc.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_written_marks_logic.cpp`
- `tests/fuzz_diskimage.cpp`
- `tests/ikbd_irq_timing_logic.cpp`
- `tests/mfp_pulse_logic.cpp`
- `tests/scc_async_logic.cpp`
- `tests/selftest_logic.cpp`
- `tests/stx_absent_track_logic.cpp`
- `tests/tt_sdlc_logic.cpp`

## Audit Trail

- EXTRACTED: 201 (47%)
- INFERRED: 226 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*