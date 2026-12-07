# Community 128

> 31 nodes

## Key Concepts

- **.produceFrame()** (25 connections) — `src/audio/Audio.hpp`
- **mixEmulatedFrame()** (20 connections) — `src/core/AudioMix.cpp`
- **SampleRing** (15 connections) — `src/audio/SampleRing.hpp`
- **.render()** (5 connections) — `src/audio/Audio.hpp`
- **Audio::start()** (4 connections) — `src/audio/Audio.cpp`
- **.clearEvents()** (4 connections) — `src/core/DmaSound.hpp`
- **.available()** (4 connections) — `src/audio/SampleRing.hpp`
- **.clearEvents()** (4 connections) — `src/core/YM2149.hpp`
- **.mix()** (3 connections) — `src/audio/DriveSound.hpp`
- **.setGain()** (2 connections) — `src/audio/GmSynth.hpp`
- **.setGain()** (2 connections) — `src/audio/Mt32Synth.hpp`
- **.clear()** (2 connections) — `src/audio/SampleRing.hpp`
- **.pull()** (2 connections) — `src/audio/SampleRing.hpp`
- **.push()** (2 connections) — `src/audio/SampleRing.hpp`
- **.space()** (2 connections) — `src/audio/SampleRing.hpp`
- **.reset()** (2 connections) — `src/core/Pacing.hpp`
- **dmaGate_** (2 connections) — `src/audio/Audio.hpp`
- **falconSource_** (2 connections) — `src/audio/Audio.hpp`
- **Le synthé GM intégré cesse d'être un privilège macOS (2026-08-30)** (2 connections) — `CHANGELOG.md`
- **Page Sound : mixeur par source + choix MT-32 / CM-32L (2026-08-21)** (2 connections) — `CHANGELOG.md`
- **Son de la démo WASM : les samples redeviennent audibles (2026-08-11)** (2 connections) — `CHANGELOG.md`
- **.SampleRing()** (1 connections) — `src/audio/SampleRing.hpp`
- **.capacity()** (1 connections) — `src/audio/SampleRing.hpp`
- **atomic** (1 connections)
- **vector** (1 connections)
- *... and 6 more nodes in this community*

## Relationships

- [Community 94](Community_94.md) (7 shared connections)
- [Community 153](Community_153.md) (7 shared connections)
- [Community 168](Community_168.md) (4 shared connections)
- [Community 28](Community_28.md) (4 shared connections)
- [Community 13](Community_13.md) (4 shared connections)
- [Community 87](Community_87.md) (3 shared connections)
- [Community 408](Community_408.md) (3 shared connections)
- [Community 101](Community_101.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 41](Community_41.md) (2 shared connections)
- [Community 621](Community_621.md) (2 shared connections)
- [Community 270](Community_270.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/audio/Audio.cpp`
- `src/audio/Audio.hpp`
- `src/audio/DriveSound.hpp`
- `src/audio/GmSynth.hpp`
- `src/audio/Mt32Synth.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/AudioMix.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Pacing.hpp`
- `src/core/YM2149.hpp`

## Audit Trail

- EXTRACTED: 40 (48%)
- INFERRED: 44 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*