# Community 94

> 95 nodes

## Key Concepts

- **Audio** (59 connections) — `src/audio/Audio.hpp`
- **runDueFrames()** (33 connections) — `src/gui/AppLoop.cpp`
- **.produceFrame()** (25 connections) — `src/audio/Audio.hpp`
- **mixEmulatedFrame()** (20 connections) — `src/core/AudioMix.cpp`
- **SampleRing** (15 connections) — `src/audio/SampleRing.hpp`
- **FalconAudio** (14 connections) — `src/core/AudioMix.hpp`
- **FrameMixBuffers** (7 connections) — `src/core/AudioMix.hpp`
- **.render()** (6 connections) — `src/audio/Audio.hpp`
- **.resumeFromBreak()** (5 connections) — `src/io/Dsp56001.hpp`
- **Audio::Audio()** (5 connections) — `src/audio/Audio.cpp`
- **.setDmaGate()** (4 connections) — `src/audio/Audio.hpp`
- **.setFalconSource()** (4 connections) — `src/audio/Audio.hpp`
- **.setGm()** (4 connections) — `src/audio/Audio.hpp`
- **.setMt32()** (4 connections) — `src/audio/Audio.hpp`
- **Audio::start()** (4 connections) — `src/audio/Audio.cpp`
- **.clearEvents()** (4 connections) — `src/core/DmaSound.hpp`
- **.delivered()** (4 connections) — `src/audio/MidiInHost.hpp`
- **.available()** (4 connections) — `src/audio/SampleRing.hpp`
- **.clearEvents()** (4 connections) — `src/core/YM2149.hpp`
- **GmSynth** (3 connections) — `src/audio/Audio.hpp`
- **Mt32Synth** (3 connections) — `src/audio/Audio.hpp`
- **.lateBytes()** (3 connections) — `src/audio/MidiOutHost.hpp`
- **function** (3 connections)
- **Le synthé GM intégré cesse d'être un privilège macOS (2026-08-30)** (3 connections) — `CHANGELOG.md`
- **Crossbar** (2 connections) — `src/core/AudioMix.hpp`
- *... and 70 more nodes in this community*

## Relationships

- [Community 550](Community_550.md) (16 shared connections)
- [Community 136](Community_136.md) (9 shared connections)
- [Community 81](Community_81.md) (8 shared connections)
- [Community 13](Community_13.md) (8 shared connections)
- [Community 62](Community_62.md) (7 shared connections)
- [Community 42](Community_42.md) (5 shared connections)
- [Community 102](Community_102.md) (4 shared connections)
- [Community 220](Community_220.md) (4 shared connections)
- [Community 149](Community_149.md) (3 shared connections)
- [Community 100](Community_100.md) (3 shared connections)
- [Community 32](Community_32.md) (3 shared connections)
- [Community 28](Community_28.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/audio/Audio.cpp`
- `src/audio/Audio.hpp`
- `src/audio/GmSynth.hpp`
- `src/audio/MidiInHost.hpp`
- `src/audio/MidiOutHost.hpp`
- `src/audio/Mt32Synth.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/AudioMix.cpp`
- `src/core/AudioMix.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Pacing.hpp`
- `src/core/YM2149.hpp`
- `src/gui/AppLoop.cpp`
- `src/io/Dsp56001.hpp`

## Audit Trail

- EXTRACTED: 130 (60%)
- INFERRED: 88 (40%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*