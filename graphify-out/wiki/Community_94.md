# Community 94

> 67 nodes

## Key Concepts

- **Audio** (62 connections) — `src/audio/Audio.hpp`
- **FalconAudio** (15 connections) — `src/core/AudioMix.hpp`
- **presentAudio()** (8 connections) — `src/libretro/neost_libretro.cpp`
- **.start()** (7 connections) — `src/audio/Audio.hpp`
- **.falconAudio()** (7 connections) — `src/core/Machine.hpp`
- **.setLatencyMs()** (5 connections) — `src/audio/Audio.hpp`
- **produceAudioFrame()** (5 connections) — `src/android/main_android.cpp`
- **drainAudio()** (5 connections) — `src/libretro/neost_libretro.cpp`
- **Mode kiosk — invariants d'implémentation (`gui/AppInit.cpp`, `gui/AppLoop.cpp`, `gui/KioskMenu.cpp`)** (5 connections) — `DEV.md`
- **GmSynth** (4 connections) — `src/audio/Audio.hpp`
- **Mt32Synth** (4 connections) — `src/audio/Audio.hpp`
- **Audio::Audio()** (4 connections) — `src/audio/Audio.cpp`
- **.effectiveLatencyMs()** (4 connections) — `src/audio/Audio.hpp`
- **.setDmaGate()** (4 connections) — `src/audio/Audio.hpp`
- **.setFalconSource()** (4 connections) — `src/audio/Audio.hpp`
- **.setGm()** (4 connections) — `src/audio/Audio.hpp`
- **.setMt32()** (4 connections) — `src/audio/Audio.hpp`
- **2026-11-27 — Restes de la chasse : TAI au RESET, états forgés, web, fuzz des archives** (4 connections) — `CHANGELOG.md`
- **function** (3 connections)
- **Borne Raspberry Pi : démarrage direct + latence audio réglable (2026-08-02)** (3 connections) — `CHANGELOG.md`
- **.stop()** (2 connections) — `src/audio/Audio.hpp`
- **.rate()** (2 connections) — `src/audio/Audio.hpp`
- **Audio::stop()** (2 connections) — `src/audio/Audio.cpp`
- **.clear()** (2 connections) — `src/audio/SampleRing.hpp`
- **.reset()** (2 connections) — `src/core/Pacing.hpp`
- *... and 42 more nodes in this community*

## Relationships

- [Community 54](Community_54.md) (16 shared connections)
- [Community 127](Community_127.md) (12 shared connections)
- [Community 609](Community_609.md) (5 shared connections)
- [Community 255](Community_255.md) (4 shared connections)
- [Community 62](Community_62.md) (3 shared connections)
- [Community 398](Community_398.md) (3 shared connections)
- [Community 594](Community_594.md) (3 shared connections)
- [Community 121](Community_121.md) (3 shared connections)
- [Community 91](Community_91.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 13](Community_13.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/android/main_android.cpp`
- `src/audio/Audio.cpp`
- `src/audio/Audio.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/AudioMix.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/libretro/neost_libretro.cpp`

## Audit Trail

- EXTRACTED: 106 (76%)
- INFERRED: 34 (24%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*