# Community 875

> 97 nodes

## Key Concepts

- **main()** (102 connections) — `src/headless/main_headless.cpp`
- **.reconfigure()** (53 connections) — `src/core/Machine.hpp`
- **Machine::Machine()** (27 connections) — `src/core/Machine.cpp`
- **Tracer** (23 connections) — `src/core/Tracer.hpp`
- **.frameCycles()** (15 connections) — `src/core/Machine.hpp`
- **machineHasDmaSound()** (14 connections) — `src/core/MachineType.hpp`
- **Clavier, souris, joystick (ACIA 6850 / IKBD HD6301)** (12 connections) — `docs/IMPLEMENTED.md`
- **machineHasBlitter()** (11 connections) — `src/core/MachineType.hpp`
- **Workstation** (10 connections) — `src/Workstation.hpp`
- **CpuCore** (10 connections) — `src/core/Cpu68k.hpp`
- **.parseCore()** (9 connections) — `src/core/Cpu68k.hpp`
- **machineHasScc()** (9 connections) — `src/core/MachineType.hpp`
- **produceAudioFrame()** (9 connections) — `src/web/main_web.cpp`
- **.setNovaEnabled()** (8 connections) — `src/core/Bus.hpp`
- **.applyAudioPath()** (8 connections) — `src/core/Machine.hpp`
- **.configure()** (8 connections) — `src/Workstation.hpp`
- **presentAudio()** (8 connections) — `src/libretro/neost_libretro.cpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **.setHostJournal()** (7 connections) — `src/io/GemdosHd.hpp`
- **.falconAudio()** (7 connections) — `src/core/Machine.hpp`
- **serialLoopbackSelfTest()** (7 connections) — `src/headless/main_headless.cpp`
- **Audit Hatari, 10ᵉ passe : le banc Super Hang-On, la chaîne son STE et sa chasse, en détail (2026-08-06/07)** (7 connections) — `CHANGELOG.md`
- **.coreName()** (6 connections) — `src/core/Cpu68k.hpp`
- **.selectedFloppyInserted()** (6 connections) — `src/io/Fdc.hpp`
- **.setHpfBypass()** (6 connections) — `src/core/YM2149.hpp`
- *... and 72 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (27 shared connections)
- [Community 49](Community_49.md) (22 shared connections)
- [Community 757](Community_757.md) (20 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 14](Community_14.md) (14 shared connections)
- [Community 290](Community_290.md) (9 shared connections)
- [Community 472](Community_472.md) (8 shared connections)
- [Community 13](Community_13.md) (7 shared connections)
- [Community 85](Community_85.md) (7 shared connections)
- [Community 69](Community_69.md) (7 shared connections)
- [Community 54](Community_54.md) (6 shared connections)
- [Community 163](Community_163.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `src/Workstation.hpp`
- `src/android/main_android.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Tracer.cpp`
- `src/core/Tracer.hpp`
- `src/core/YM2149.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Scc.hpp`
- `src/libretro/neost_libretro.cpp`
- `src/web/main_web.cpp`

## Audit Trail

- EXTRACTED: 195 (45%)
- INFERRED: 236 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*