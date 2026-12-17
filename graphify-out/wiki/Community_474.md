# Community 474

> 59 nodes

## Key Concepts

- **.reconfigure()** (52 connections) — `src/core/Machine.hpp`
- **Machine::Machine()** (25 connections) — `src/core/Machine.cpp`
- **FalconCpu** (16 connections) — `src/core/MachineType.hpp`
- **.frameCycles()** (14 connections) — `src/core/Machine.hpp`
- **machineHasDmaSound()** (14 connections) — `src/core/MachineType.hpp`
- **.setFalconCpu()** (11 connections) — `src/core/Machine.hpp`
- **machineHasBlitter()** (11 connections) — `src/core/MachineType.hpp`
- **machineHasScc()** (9 connections) — `src/core/MachineType.hpp`
- **produceAudioFrame()** (9 connections) — `src/web/main_web.cpp`
- **.applyAudioPath()** (8 connections) — `src/core/Machine.hpp`
- **presentAudio()** (8 connections) — `src/libretro/neost_libretro.cpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **.falconAudio()** (7 connections) — `src/core/Machine.hpp`
- **Audit Hatari, 10ᵉ passe : le banc Super Hang-On, la chaîne son STE et sa chasse, en détail (2026-08-06/07)** (7 connections) — `CHANGELOG.md`
- **.setFalconCpu()** (5 connections) — `src/core/Cpu68k.hpp`
- **.iack()** (5 connections) — `src/io/Mfp.hpp`
- **Bus::buildIoFault()** (5 connections) — `src/core/Bus.cpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **produceAudioFrame()** (5 connections) — `src/android/main_android.cpp`
- **machineHasCrossbar()** (5 connections) — `src/core/MachineType.hpp`
- **machineHasDsp()** (5 connections) — `src/core/MachineType.hpp`
- **drawNetworkPage()** (5 connections) — `src/gui/MediaPages.cpp`
- **drainAudio()** (5 connections) — `src/libretro/neost_libretro.cpp`
- **2026-11-27 — Restes de la chasse : TAI au RESET, états forgés, web, fuzz des archives** (5 connections) — `CHANGELOG.md`
- **15. E/S : imprimante, joypads, joysticks — `Machine.cpp`, `StePads.hpp`, `JoystickInput.hpp` ↔ `psg.c`, `printer.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 34 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (20 shared connections)
- [Community 51](Community_51.md) (15 shared connections)
- [Community 6](Community_6.md) (13 shared connections)
- [Community 736](Community_736.md) (10 shared connections)
- [Community 27](Community_27.md) (10 shared connections)
- [Community 9](Community_9.md) (10 shared connections)
- [Community 14](Community_14.md) (9 shared connections)
- [Community 757](Community_757.md) (8 shared connections)
- [Community 54](Community_54.md) (6 shared connections)
- [Community 13](Community_13.md) (6 shared connections)
- [Community 70](Community_70.md) (4 shared connections)
- [Community 121](Community_121.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/archive/steem-4.2.1/mfp_cpu_blitter.md`
- `src/android/main_android.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/YM2149.hpp`
- `src/gui/MediaPages.cpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `src/libretro/neost_libretro.cpp`
- `src/web/main_web.cpp`

## Audit Trail

- EXTRACTED: 107 (41%)
- INFERRED: 152 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*