# Community 189

> 28 nodes

## Key Concepts

- **machineIsSte()** (27 connections) — `src/core/MachineType.hpp`
- **.wakestate()** (15 connections) — `src/core/Shifter.hpp`
- **machineHasDmaSound()** (14 connections) — `src/core/MachineType.hpp`
- **.frameCycles()** (12 connections) — `src/core/Machine.hpp`
- **loadWithSavedWakeState()** (10 connections) — `src/libretro/neost_libretro.cpp`
- **Hypothèses ST dans le code — ce que le TT et le Falcon remettent en cause** (10 connections) — `docs/HYPOTHESES_ST.md`
- **timing()** (8 connections) — `src/core/VideoGlue.hpp`
- **presentAudio()** (8 connections) — `src/libretro/neost_libretro.cpp`
- **.falconAudio()** (7 connections) — `src/core/Machine.hpp`
- **testTtAudioLevel()** (7 connections) — `tests/tt_audio_level_logic.cpp`
- **machineHasWakeState()** (6 connections) — `src/core/MachineType.hpp`
- **Bus::buildIoFault()** (5 connections) — `src/core/Bus.cpp`
- **.setCycleClock()** (5 connections) — `src/core/DmaSound.hpp`
- **produceAudioFrame()** (5 connections) — `src/android/main_android.cpp`
- **drainAudio()** (5 connections) — `src/libretro/neost_libretro.cpp`
- **VideoGlue::updateGlueRes()** (4 connections) — `src/core/VideoGlue.cpp`
- **2026-11-27 — Restes de la chasse : TAI au RESET, états forgés, web, fuzz des archives** (4 connections) — `CHANGELOG.md`
- **3. Types de machine** (4 connections) — `docs/HYPOTHESES_ST.md`
- **5. Vidéo, par classe** (4 connections) — `docs/HYPOTHESES_ST.md`
- **VideoGlue::updateGlueState()** (3 connections) — `src/core/VideoGlue.cpp`
- **.claimsDmaSnd()** (2 connections) — `src/core/Bus.hpp`
- **.claimsStePads()** (2 connections) — `src/core/Bus.hpp`
- **filterAudio()** (2 connections) — `src/libretro/neost_libretro.cpp`
- **function** (2 connections)
- **border336At** (2 connections) — `src/core/Shifter.hpp`
- *... and 3 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (8 shared connections)
- [Community 47](Community_47.md) (7 shared connections)
- [Community 85](Community_85.md) (6 shared connections)
- [Community 158](Community_158.md) (5 shared connections)
- [Community 583](Community_583.md) (4 shared connections)
- [Community 121](Community_121.md) (4 shared connections)
- [Community 169](Community_169.md) (4 shared connections)
- [Community 142](Community_142.md) (3 shared connections)
- [Community 94](Community_94.md) (3 shared connections)
- [Community 68](Community_68.md) (3 shared connections)
- [Community 272](Community_272.md) (3 shared connections)
- [Community 215](Community_215.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HYPOTHESES_ST.md`
- `src/android/main_android.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/core/VideoGlue.hpp`
- `src/libretro/neost_libretro.cpp`
- `tests/tt_audio_level_logic.cpp`

## Audit Trail

- EXTRACTED: 51 (36%)
- INFERRED: 91 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*