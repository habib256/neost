# Community 94

> 142 nodes

## Key Concepts

- **Audio** (64 connections) — `src/audio/Audio.hpp`
- **.produceFrame()** (26 connections) — `src/audio/Audio.hpp`
- **testPacing()** (21 connections) — `tests/selftest_logic.cpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **SampleRing** (17 connections) — `src/audio/SampleRing.hpp`
- **FalconAudio** (15 connections) — `src/core/AudioMix.hpp`
- **AudioPacer** (15 connections) — `src/core/Pacing.hpp`
- **FramePacer** (13 connections) — `src/core/Pacing.hpp`
- **.start()** (8 connections) — `src/audio/Audio.hpp`
- **Borne NeoST sur Raspberry Pi — démarrage direct sur l'émulateur** (8 connections) — `packaging/raspberry/README.md`
- **.render()** (7 connections) — `src/audio/Audio.hpp`
- **.resync()** (7 connections) — `src/core/Pacing.hpp`
- **.runDue()** (7 connections) — `src/core/Pacing.hpp`
- **cpuHz()** (7 connections) — `src/core/Pacing.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (7 connections) — `CHANGELOG.md`
- **StereoClock** (6 connections) — `src/audio/SampleRing.hpp`
- **.due()** (6 connections) — `src/core/Pacing.hpp`
- **frameMillis()** (6 connections) — `src/core/Pacing.hpp`
- **7. 📦 Livraison et interface** (6 connections) — `TODO.md`
- **Cœur libretro** (6 connections) — `TODO.md`
- **.setLatencyMs()** (5 connections) — `src/audio/Audio.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **.samplesForFrame()** (5 connections) — `src/core/Pacing.hpp`
- **Mode kiosk — invariants d'implémentation (`gui/AppInit.cpp`, `gui/AppLoop.cpp`, `gui/KioskMenu.cpp`)** (5 connections) — `DEV.md`
- *... and 117 more nodes in this community*

## Relationships

- [Community 757](Community_757.md) (14 shared connections)
- [Community 173](Community_173.md) (13 shared connections)
- [Community 541](Community_541.md) (9 shared connections)
- [Community 405](Community_405.md) (9 shared connections)
- [Community 130](Community_130.md) (6 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 195](Community_195.md) (5 shared connections)
- [Community 49](Community_49.md) (5 shared connections)
- [Community 574](Community_574.md) (5 shared connections)
- [Community 672](Community_672.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 70](Community_70.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `TODO.md`
- `packaging/raspberry/README.md`
- `src/audio/Audio.cpp`
- `src/audio/Audio.hpp`
- `src/audio/GmSynth.hpp`
- `src/audio/Mt32Synth.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/AudioMix.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Shifter.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 202 (65%)
- INFERRED: 107 (35%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*