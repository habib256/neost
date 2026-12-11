# Community 640

> 30 nodes

## Key Concepts

- **.produceFrame()** (25 connections) — `src/audio/Audio.hpp`
- **mixEmulatedFrame()** (20 connections) — `src/core/AudioMix.cpp`
- **SampleRing** (15 connections) — `src/audio/SampleRing.hpp`
- **.render()** (6 connections) — `src/audio/Audio.hpp`
- **Audio::start()** (4 connections) — `src/audio/Audio.cpp`
- **.clearEvents()** (4 connections) — `src/core/DmaSound.hpp`
- **.available()** (4 connections) — `src/audio/SampleRing.hpp`
- **.clearEvents()** (4 connections) — `src/core/YM2149.hpp`
- **.setGain()** (2 connections) — `src/audio/GmSynth.hpp`
- **.setGain()** (2 connections) — `src/audio/Mt32Synth.hpp`
- **.capacity()** (2 connections) — `src/audio/SampleRing.hpp`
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
- **atomic** (1 connections)
- **vector** (1 connections)
- **buf_** (1 connections) — `src/audio/SampleRing.hpp`
- *... and 5 more nodes in this community*

## Relationships

- [Community 94](Community_94.md) (7 shared connections)
- [Community 118](Community_118.md) (5 shared connections)
- [Community 13](Community_13.md) (4 shared connections)
- [Community 397](Community_397.md) (3 shared connections)
- [Community 111](Community_111.md) (3 shared connections)
- [Community 62](Community_62.md) (3 shared connections)
- [Community 272](Community_272.md) (3 shared connections)
- [Community 133](Community_133.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 65](Community_65.md) (2 shared connections)
- [Community 298](Community_298.md) (2 shared connections)
- [Community 28](Community_28.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/audio/Audio.cpp`
- `src/audio/Audio.hpp`
- `src/audio/GmSynth.hpp`
- `src/audio/Mt32Synth.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/AudioMix.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Pacing.hpp`
- `src/core/YM2149.hpp`

## Audit Trail

- EXTRACTED: 38 (46%)
- INFERRED: 45 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*