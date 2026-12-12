# Community 94

> 92 nodes

## Key Concepts

- **appInit()** (87 connections) — `src/gui/AppInit.cpp`
- **Audio** (62 connections) — `src/audio/Audio.hpp`
- **runDueFrames()** (41 connections) — `src/gui/AppLoop.cpp`
- **mixEmulatedFrame()** (21 connections) — `src/core/AudioMix.cpp`
- **FalconAudio** (15 connections) — `src/core/AudioMix.hpp`
- **parseCommandLine()** (9 connections) — `src/gui/AppInit.cpp`
- **FrameMixBuffers** (8 connections) — `src/core/AudioMix.hpp`
- **.start()** (7 connections) — `src/audio/Audio.hpp`
- **A9 — `main.cpp` passe de 5 100 lignes à 28 (2026-08-30)** (7 connections) — `CHANGELOG.md`
- **.setLatencyMs()** (5 connections) — `src/audio/Audio.hpp`
- **Mode kiosk — invariants d'implémentation (`gui/AppInit.cpp`, `gui/AppLoop.cpp`, `gui/KioskMenu.cpp`)** (5 connections) — `DEV.md`
- **GmSynth** (4 connections) — `src/audio/Audio.hpp`
- **Mt32Synth** (4 connections) — `src/audio/Audio.hpp`
- **Audio::Audio()** (4 connections) — `src/audio/Audio.cpp`
- **.effectiveLatencyMs()** (4 connections) — `src/audio/Audio.hpp`
- **.setDmaGate()** (4 connections) — `src/audio/Audio.hpp`
- **.setFalconSource()** (4 connections) — `src/audio/Audio.hpp`
- **.setGm()** (4 connections) — `src/audio/Audio.hpp`
- **.setMt32()** (4 connections) — `src/audio/Audio.hpp`
- **.clearEvents()** (4 connections) — `src/core/DmaSound.hpp`
- **.setWriteProtect()** (4 connections) — `src/io/GemdosHd.hpp`
- **.dropped()** (4 connections) — `src/audio/MidiInHost.hpp`
- **.clearEvents()** (4 connections) — `src/core/YM2149.hpp`
- **Bug hunt sur les travaux du 27-30 août : quatre bugs, quatre correctifs, quatre tests (2026-08-30)** (4 connections) — `CHANGELOG.md`
- **.midiLearnUids()** (3 connections) — `src/gui/App.hpp`
- *... and 67 more nodes in this community*

## Relationships

- [Community 54](Community_54.md) (25 shared connections)
- [Community 573](Community_573.md) (15 shared connections)
- [Community 118](Community_118.md) (12 shared connections)
- [Community 10](Community_10.md) (10 shared connections)
- [Community 303](Community_303.md) (10 shared connections)
- [Community 481](Community_481.md) (9 shared connections)
- [Community 215](Community_215.md) (6 shared connections)
- [Community 91](Community_91.md) (6 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 300](Community_300.md) (5 shared connections)
- [Community 174](Community_174.md) (4 shared connections)
- [Community 133](Community_133.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/audio/Audio.cpp`
- `src/audio/Audio.hpp`
- `src/audio/DriveSound.hpp`
- `src/audio/MidiInHost.hpp`
- `src/audio/MidiOutHost.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/AudioMix.cpp`
- `src/core/AudioMix.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Pacing.hpp`
- `src/core/YM2149.hpp`
- `src/gui/App.hpp`
- `src/gui/AppConfig.hpp`
- `src/gui/AppInit.cpp`
- `src/gui/AppLoop.cpp`
- `src/gui/HeatMapHarness.cpp`
- `src/io/Dsp56001.hpp`
- `src/io/GemdosHd.hpp`

## Audit Trail

- EXTRACTED: 137 (45%)
- INFERRED: 165 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*