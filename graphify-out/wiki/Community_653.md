# Community 653

> 121 nodes

## Key Concepts

- **.runTo()** (110 connections) — `src/core/Scheduler.hpp`
- **.liveNow()** (97 connections) — `src/core/Scheduler.hpp`
- **.read8()** (71 connections) — `src/io/Mfp.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (51 connections) — `src/core/Scheduler.hpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (23 connections) — `CHANGELOG.md`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **Rig** (16 connections) — `tests/ikbd_monitor_logic.cpp`
- **testMfpBreak()** (16 connections) — `tests/mfp_break_logic.cpp`
- **testMfpUnderrun()** (16 connections) — `tests/mfp_underrun_logic.cpp`
- **.readTimerData()** (13 connections) — `src/io/Mfp.hpp`
- **testIkbdTxControl()** (13 connections) — `tests/ikbd_tx_control_logic.cpp`
- **Rig** (12 connections) — `tests/ikbd_sci_reset_logic.cpp`
- **testMidiBreak()** (12 connections) — `tests/midi_break_logic.cpp`
- **testMidiTxControl()** (12 connections) — `tests/midi_tx_control_logic.cpp`
- **Interruptions (MFP 68901)** (12 connections) — `docs/IMPLEMENTED.md`
- **Ikbd::onJoystickMonitor()** (11 connections) — `src/io/Ikbd.cpp`
- **testMidiTxReclock()** (11 connections) — `tests/midi_tx_reclock_logic.cpp`
- **.setSerialSink()** (10 connections) — `src/io/Mfp.hpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **testMidiRxPhase()** (10 connections) — `tests/midi_rx_phase_logic.cpp`
- *... and 96 more nodes in this community*

## Relationships

- [Community 303](Community_303.md) (73 shared connections)
- [Community 6](Community_6.md) (67 shared connections)
- [Community 18](Community_18.md) (65 shared connections)
- [Community 10](Community_10.md) (43 shared connections)
- [Community 245](Community_245.md) (28 shared connections)
- [Community 292](Community_292.md) (28 shared connections)
- [Community 334](Community_334.md) (16 shared connections)
- [Community 402](Community_402.md) (16 shared connections)
- [Community 37](Community_37.md) (15 shared connections)
- [Community 114](Community_114.md) (15 shared connections)
- [Community 627](Community_627.md) (13 shared connections)
- [Community 27](Community_27.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `docs/MOIRA_WINUAE_CONVERGENCE.md`
- `docs/PERFORMANCE.md`
- `extern/moira/Moira/Moira.h`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/net/HayesModem.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_written_marks_logic.cpp`
- `tests/ikbd_keycode_logic.cpp`
- `tests/ikbd_monitor_logic.cpp`

## Audit Trail

- EXTRACTED: 226 (29%)
- INFERRED: 566 (71%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*