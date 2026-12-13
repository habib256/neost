# Community 94

> 157 nodes

## Key Concepts

- **Audio** (64 connections) — `src/audio/Audio.hpp`
- **.produceFrame()** (26 connections) — `src/audio/Audio.hpp`
- **mixEmulatedFrame()** (21 connections) — `src/core/AudioMix.cpp`
- **testPacing()** (21 connections) — `tests/selftest_logic.cpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **SampleRing** (17 connections) — `src/audio/SampleRing.hpp`
- **FalconAudio** (15 connections) — `src/core/AudioMix.hpp`
- **AudioPacer** (15 connections) — `src/core/Pacing.hpp`
- **DEV.md — Guide développeur NeoST** (14 connections) — `DEV.md`
- **FramePacer** (13 connections) — `src/core/Pacing.hpp`
- **FrameMixBuffers** (8 connections) — `src/core/AudioMix.hpp`
- **Architecture** (8 connections) — `DEV.md`
- **Borne NeoST sur Raspberry Pi — démarrage direct sur l'émulateur** (8 connections) — `packaging/raspberry/README.md`
- **.render()** (7 connections) — `src/audio/Audio.hpp`
- **.start()** (7 connections) — `src/audio/Audio.hpp`
- **.resync()** (7 connections) — `src/core/Pacing.hpp`
- **.runDue()** (7 connections) — `src/core/Pacing.hpp`
- **cpuHz()** (7 connections) — `src/core/Pacing.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (7 connections) — `CHANGELOG.md`
- **StereoClock** (6 connections) — `src/audio/SampleRing.hpp`
- **.due()** (6 connections) — `src/core/Pacing.hpp`
- **frameMillis()** (6 connections) — `src/core/Pacing.hpp`
- **.setLatencyMs()** (5 connections) — `src/audio/Audio.hpp`
- **.samplesForFrame()** (5 connections) — `src/core/Pacing.hpp`
- **Mode kiosk — invariants d'implémentation (`gui/AppInit.cpp`, `gui/AppLoop.cpp`, `gui/KioskMenu.cpp`)** (5 connections) — `DEV.md`
- *... and 132 more nodes in this community*

## Relationships

- [Community 127](Community_127.md) (15 shared connections)
- [Community 699](Community_699.md) (13 shared connections)
- [Community 54](Community_54.md) (9 shared connections)
- [Community 405](Community_405.md) (9 shared connections)
- [Community 62](Community_62.md) (8 shared connections)
- [Community 281](Community_281.md) (7 shared connections)
- [Community 13](Community_13.md) (7 shared connections)
- [Community 130](Community_130.md) (7 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 707](Community_707.md) (5 shared connections)
- [Community 87](Community_87.md) (5 shared connections)
- [Community 113](Community_113.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `packaging/raspberry/README.md`
- `src/audio/Audio.cpp`
- `src/audio/Audio.hpp`
- `src/audio/GmSynth.hpp`
- `src/audio/Mt32Synth.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/AudioMix.cpp`
- `src/core/AudioMix.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/YM2149.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 224 (65%)
- INFERRED: 120 (35%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*