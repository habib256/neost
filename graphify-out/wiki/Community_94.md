# Community 94

> 80 nodes

## Key Concepts

- **Audio** (64 connections) — `src/audio/Audio.hpp`
- **SampleRing** (17 connections) — `src/audio/SampleRing.hpp`
- **FalconAudio** (15 connections) — `src/core/AudioMix.hpp`
- **FrameMixBuffers** (8 connections) — `src/core/AudioMix.hpp`
- **.render()** (7 connections) — `src/audio/Audio.hpp`
- **.start()** (7 connections) — `src/audio/Audio.hpp`
- **StereoClock** (6 connections) — `src/audio/SampleRing.hpp`
- **.setLatencyMs()** (5 connections) — `src/audio/Audio.hpp`
- **Mode kiosk — invariants d'implémentation (`gui/AppInit.cpp`, `gui/AppLoop.cpp`, `gui/KioskMenu.cpp`)** (5 connections) — `DEV.md`
- **GmSynth** (4 connections) — `src/audio/Audio.hpp`
- **Mt32Synth** (4 connections) — `src/audio/Audio.hpp`
- **Audio::Audio()** (4 connections) — `src/audio/Audio.cpp`
- **.effectiveLatencyMs()** (4 connections) — `src/audio/Audio.hpp`
- **.setGm()** (4 connections) — `src/audio/Audio.hpp`
- **.setMt32()** (4 connections) — `src/audio/Audio.hpp`
- **.available()** (4 connections) — `src/audio/SampleRing.hpp`
- **.pullAdaptiveStereo()** (4 connections) — `src/audio/SampleRing.hpp`
- **.pull()** (3 connections) — `src/audio/SampleRing.hpp`
- **.push()** (3 connections) — `src/audio/SampleRing.hpp`
- **Borne Raspberry Pi : démarrage direct + latence audio réglable (2026-08-02)** (3 connections) — `CHANGELOG.md`
- **.stop()** (2 connections) — `src/audio/Audio.hpp`
- **Audio::stop()** (2 connections) — `src/audio/Audio.cpp`
- **.capacity()** (2 connections) — `src/audio/SampleRing.hpp`
- **.clear()** (2 connections) — `src/audio/SampleRing.hpp`
- **.space()** (2 connections) — `src/audio/SampleRing.hpp`
- *... and 55 more nodes in this community*

## Relationships

- [Community 573](Community_573.md) (11 shared connections)
- [Community 699](Community_699.md) (9 shared connections)
- [Community 62](Community_62.md) (6 shared connections)
- [Community 54](Community_54.md) (6 shared connections)
- [Community 117](Community_117.md) (5 shared connections)
- [Community 319](Community_319.md) (4 shared connections)
- [Community 356](Community_356.md) (3 shared connections)
- [Community 167](Community_167.md) (3 shared connections)
- [Community 223](Community_223.md) (2 shared connections)
- [Community 118](Community_118.md) (2 shared connections)
- [Community 10](Community_10.md) (1 shared connections)
- [Community 239](Community_239.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/audio/Audio.cpp`
- `src/audio/Audio.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/AudioMix.hpp`
- `src/core/Pacing.hpp`

## Audit Trail

- EXTRACTED: 123 (82%)
- INFERRED: 27 (18%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*