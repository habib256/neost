# Community 174

> 55 nodes

## Key Concepts

- **runDueFrames()** (42 connections) — `src/gui/AppLoop.cpp`
- **DriveSound** (30 connections) — `src/audio/DriveSound.hpp`
- **machineHasDmaSound()** (14 connections) — `src/core/MachineType.hpp`
- **FdcSound** (13 connections) — `src/io/Fdc.hpp`
- **.frameCycles()** (12 connections) — `src/core/Machine.hpp`
- **produceAudioFrame()** (9 connections) — `src/web/main_web.cpp`
- **presentAudio()** (8 connections) — `src/libretro/neost_libretro.cpp`
- **.start()** (7 connections) — `src/audio/Audio.hpp`
- **.falconAudio()** (7 connections) — `src/core/Machine.hpp`
- **.init()** (6 connections) — `src/audio/DriveSound.hpp`
- **.selectedFloppyInserted()** (6 connections) — `src/io/Fdc.hpp`
- **.breakHit()** (5 connections) — `src/io/Dsp56001.hpp`
- **.setLatencyMs()** (5 connections) — `src/audio/Audio.hpp`
- **.debugBreakHit()** (5 connections) — `src/core/Machine.hpp`
- **produceAudioFrame()** (5 connections) — `src/android/main_android.cpp`
- **drainAudio()** (5 connections) — `src/libretro/neost_libretro.cpp`
- **Mode kiosk — invariants d'implémentation (`gui/AppInit.cpp`, `gui/AppLoop.cpp`, `gui/KioskMenu.cpp`)** (5 connections) — `DEV.md`
- **.onEvent()** (4 connections) — `src/audio/DriveSound.hpp`
- **.shutdown()** (4 connections) — `src/audio/DriveSound.hpp`
- **.effectiveLatencyMs()** (4 connections) — `src/audio/Audio.hpp`
- **.dropped()** (4 connections) — `src/audio/MidiInHost.hpp`
- **2026-11-27 — Restes de la chasse : TAI au RESET, états forgés, web, fuzz des archives** (4 connections) — `CHANGELOG.md`
- **.resumeFromBreak()** (3 connections) — `src/io/Dsp56001.hpp`
- **.ok()** (3 connections) — `src/audio/Audio.hpp`
- **.~DriveSound()** (3 connections) — `src/audio/DriveSound.hpp`
- *... and 30 more nodes in this community*

## Relationships

- [Community 54](Community_54.md) (18 shared connections)
- [Community 609](Community_609.md) (8 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 213](Community_213.md) (4 shared connections)
- [Community 573](Community_573.md) (4 shared connections)
- [Community 475](Community_475.md) (4 shared connections)
- [Community 13](Community_13.md) (4 shared connections)
- [Community 94](Community_94.md) (4 shared connections)
- [Community 121](Community_121.md) (4 shared connections)
- [Community 296](Community_296.md) (4 shared connections)
- [Community 594](Community_594.md) (3 shared connections)
- [Community 47](Community_47.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/android/main_android.cpp`
- `src/audio/Audio.hpp`
- `src/audio/DriveSound.cpp`
- `src/audio/DriveSound.hpp`
- `src/audio/MidiInHost.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Pacing.hpp`
- `src/gui/AppLoop.cpp`
- `src/io/Dsp56001.hpp`
- `src/io/Fdc.hpp`
- `src/libretro/neost_libretro.cpp`
- `src/web/main_web.cpp`

## Audit Trail

- EXTRACTED: 86 (46%)
- INFERRED: 100 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*