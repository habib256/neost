# Community 94

> 133 nodes

## Key Concepts

- **Audio** (64 connections) — `src/audio/Audio.hpp`
- **testPacing()** (21 connections) — `tests/selftest_logic.cpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **SampleRing** (17 connections) — `src/audio/SampleRing.hpp`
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
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **.rollFrameInInstruction_()** (5 connections) — `src/core/Machine.hpp`
- **.setLatencyMs()** (5 connections) — `src/audio/Audio.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **.samplesForFrame()** (5 connections) — `src/core/Pacing.hpp`
- **2. Installation** (5 connections) — `packaging/raspberry/README.md`
- **GmSynth** (4 connections) — `src/audio/Audio.hpp`
- **Mt32Synth** (4 connections) — `src/audio/Audio.hpp`
- **Audio::Audio()** (4 connections) — `src/audio/Audio.cpp`
- *... and 108 more nodes in this community*

## Relationships

- [Community 541](Community_541.md) (14 shared connections)
- [Community 195](Community_195.md) (10 shared connections)
- [Community 723](Community_723.md) (9 shared connections)
- [Community 405](Community_405.md) (9 shared connections)
- [Community 130](Community_130.md) (6 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 24](Community_24.md) (5 shared connections)
- [Community 319](Community_319.md) (4 shared connections)
- [Community 141](Community_141.md) (3 shared connections)
- [Community 70](Community_70.md) (3 shared connections)
- [Community 49](Community_49.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CPU_SWAP_GATE.md`
- `packaging/raspberry/README.md`
- `src/audio/Audio.cpp`
- `src/audio/Audio.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Scheduler.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 191 (68%)
- INFERRED: 90 (32%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*