# Community 94

> 130 nodes

## Key Concepts

- **Audio** (64 connections) — `src/audio/Audio.hpp`
- **runDueFrames()** (45 connections) — `src/gui/AppLoop.cpp`
- **.produceFrame()** (26 connections) — `src/audio/Audio.hpp`
- **mixEmulatedFrame()** (21 connections) — `src/core/AudioMix.cpp`
- **SampleRing** (17 connections) — `src/audio/SampleRing.hpp`
- **FalconAudio** (15 connections) — `src/core/AudioMix.hpp`
- **AudioPacer** (15 connections) — `src/core/Pacing.hpp`
- **FrameMixBuffers** (8 connections) — `src/core/AudioMix.hpp`
- **.start()** (8 connections) — `src/audio/Audio.hpp`
- **Borne NeoST sur Raspberry Pi — démarrage direct sur l'émulateur** (8 connections) — `packaging/raspberry/README.md`
- **.render()** (7 connections) — `src/audio/Audio.hpp`
- **StereoClock** (6 connections) — `src/audio/SampleRing.hpp`
- **.debugBreakHit()** (6 connections) — `src/core/Machine.hpp`
- **7. 📦 Livraison et interface** (6 connections) — `TODO.md`
- **.frame()** (5 connections) — `src/gui/VideoRecorder.hpp`
- **.setLatencyMs()** (5 connections) — `src/audio/Audio.hpp`
- **.samplesForFrame()** (5 connections) — `src/core/Pacing.hpp`
- **Mode kiosk — invariants d'implémentation (`gui/AppInit.cpp`, `gui/AppLoop.cpp`, `gui/KioskMenu.cpp`)** (5 connections) — `DEV.md`
- **2. Installation** (5 connections) — `packaging/raspberry/README.md`
- **.breakHit()** (4 connections) — `src/io/Dsp56001.hpp`
- **.resumeFromBreak()** (4 connections) — `src/io/Dsp56001.hpp`
- **Audio::Audio()** (4 connections) — `src/audio/Audio.cpp`
- **.effectiveLatencyMs()** (4 connections) — `src/audio/Audio.hpp`
- **.setDmaGate()** (4 connections) — `src/audio/Audio.hpp`
- **.setFalconSource()** (4 connections) — `src/audio/Audio.hpp`
- *... and 105 more nodes in this community*

## Relationships

- [Community 54](Community_54.md) (26 shared connections)
- [Community 757](Community_757.md) (12 shared connections)
- [Community 195](Community_195.md) (10 shared connections)
- [Community 349](Community_349.md) (9 shared connections)
- [Community 405](Community_405.md) (7 shared connections)
- [Community 545](Community_545.md) (6 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 44](Community_44.md) (4 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 133](Community_133.md) (4 shared connections)
- [Community 223](Community_223.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `TODO.md`
- `packaging/raspberry/README.md`
- `src/audio/Audio.cpp`
- `src/audio/Audio.hpp`
- `src/audio/DriveSound.hpp`
- `src/audio/GmSynth.hpp`
- `src/audio/MidiInHost.hpp`
- `src/audio/Mt32Synth.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/AudioMix.cpp`
- `src/core/AudioMix.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/YM2149.hpp`
- `src/gui/AppLoop.cpp`
- `src/gui/VideoRecorder.hpp`
- `src/io/Dsp56001.hpp`

## Audit Trail

- EXTRACTED: 177 (58%)
- INFERRED: 128 (42%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*