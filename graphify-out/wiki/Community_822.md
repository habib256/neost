# Community 822

> 38 nodes

## Key Concepts

- **.stepInstruction()** (27 connections) — `src/core/Machine.hpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (23 connections) — `docs/archive/CHANGELOG_0.5_et_avant.md`
- **Correspondance Hatari ↔ NeoST — où vit quoi** (14 connections) — `docs/HATARI_MAPPING.md`
- **.runMfpTimersTo()** (12 connections) — `src/core/Scheduler.hpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **9. CPU / cycles / ordonnanceur — `Cpu68k.cpp`, `Scheduler.hpp`, `Pacing.hpp` ↔ `cycInt.c`, `cycles.c`, `clocks_timings.c`, `hatari-glue.c`, `newcpu.c`** (10 connections) — `docs/HATARI_MAPPING.md`
- **Rig** (8 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **.Rig()** (7 connections) — `tests/machine_timer_b_aer_logic.cpp`
- **resetReply()** (7 connections) — `tests/ikbd_reset_window_logic.cpp`
- **TOS 2.06 : la VBL écrase le contexte sur la pile temporaire (2026-11-04)** (7 connections) — `docs/CASE_STUDIES.md`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **.frameRelCycle()** (5 connections) — `src/core/Machine.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **filenameInvalidChar()** (5 connections) — `src/io/GemdosHd.cpp`
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.Rig()** (4 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **.vbl()** (4 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **defaultWakeState()** (4 connections) — `src/core/VideoGlue.hpp`
- **fsfirst_match()** (4 connections) — `src/io/GemdosHd.cpp`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- **testIkbdResetWindow()** (3 connections) — `tests/ikbd_reset_window_logic.cpp`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `docs/archive/CHANGELOG_0.6.md`
- **TOS 2.06 : mécanisme dans la ROM** (3 connections) — `docs/CASE_STUDIES.md`
- **.video()** (2 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **envWakeState()** (2 connections) — `src/core/VideoGlue.hpp`
- *... and 13 more nodes in this community*

## Relationships

- [Community 505](Community_505.md) (12 shared connections)
- [Community 10](Community_10.md) (11 shared connections)
- [Community 6](Community_6.md) (11 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 200](Community_200.md) (4 shared connections)
- [Community 49](Community_49.md) (4 shared connections)
- [Community 244](Community_244.md) (4 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 264](Community_264.md) (4 shared connections)
- [Community 556](Community_556.md) (3 shared connections)
- [Community 38](Community_38.md) (3 shared connections)
- [Community 20](Community_20.md) (2 shared connections)

## Source Files

- `docs/CASE_STUDIES.md`
- `docs/HATARI_MAPPING.md`
- `docs/archive/CHANGELOG_0.5_et_avant.md`
- `docs/archive/CHANGELOG_0.6.md`
- `docs/archive/TOS206_DOUBLE_FAUTE_2026-11.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/VideoGlue.hpp`
- `src/io/GemdosHd.cpp`
- `tests/ikbd_reset_window_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/machine_timer_b_aer_logic.cpp`

## Audit Trail

- EXTRACTED: 64 (41%)
- INFERRED: 91 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*