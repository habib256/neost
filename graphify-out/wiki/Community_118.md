# Community 118

> 121 nodes

## Key Concepts

- **Mt32Synth** (46 connections) — `src/audio/Mt32Synth.hpp`
- **GmSynth** (42 connections) — `src/audio/GmSynth.hpp`
- **runDueFrames()** (33 connections) — `src/gui/AppLoop.cpp`
- **.produceFrame()** (25 connections) — `src/audio/Audio.hpp`
- **App::midiOutApply()** (21 connections) — `src/gui/App.cpp`
- **Mt32Synth.cpp** (21 connections) — `src/audio/Mt32Synth.cpp`
- **mixEmulatedFrame()** (20 connections) — `src/core/AudioMix.cpp`
- **syncConfigUi()** (19 connections) — `src/gui/AppLoop.cpp`
- **testGmSynth()** (11 connections) — `tests/selftest_logic.cpp`
- **NeostReport** (8 connections) — `src/audio/Mt32Synth.cpp`
- **.open()** (7 connections) — `src/audio/Mt32Synth.hpp`
- **.setMidiSinkTimed()** (7 connections) — `src/io/MidiAcia.hpp`
- **.open()** (6 connections) — `src/audio/GmSynth.hpp`
- **.sendByte()** (6 connections) — `src/net/MidiRing.hpp`
- **.isOpen()** (6 connections) — `src/audio/GmSynth.hpp`
- **Event** (5 connections) — `src/audio/Mt32Synth.hpp`
- **.addStateMsg()** (5 connections) — `src/gui/App.hpp`
- **.byteAt()** (5 connections) — `src/audio/GmSynth.hpp`
- **.render()** (5 connections) — `src/audio/GmSynth.hpp`
- **GmSynth::available()** (5 connections) — `src/audio/GmSynth.cpp`
- **.lastError()** (5 connections) — `src/audio/GmSynth.hpp`
- **MidiOutHost::synthAvailable()** (5 connections) — `src/audio/MidiOutHost.cpp`
- **.isOpen()** (5 connections) — `src/audio/Mt32Synth.hpp`
- **loadRom()** (5 connections) — `src/audio/Mt32Synth.cpp`
- **Event** (4 connections) — `src/audio/GmSynth.hpp`
- *... and 96 more nodes in this community*

## Relationships

- [Community 136](Community_136.md) (25 shared connections)
- [Community 397](Community_397.md) (11 shared connections)
- [Community 462](Community_462.md) (9 shared connections)
- [Community 94](Community_94.md) (7 shared connections)
- [Community 327](Community_327.md) (7 shared connections)
- [Community 44](Community_44.md) (7 shared connections)
- [Community 70](Community_70.md) (6 shared connections)
- [Community 220](Community_220.md) (5 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 87](Community_87.md) (5 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 102](Community_102.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/audio/Audio.hpp`
- `src/audio/GmSynth.cpp`
- `src/audio/GmSynth.hpp`
- `src/audio/MidiInHost.hpp`
- `src/audio/MidiOutHost.cpp`
- `src/audio/MidiOutHost.hpp`
- `src/audio/Mt32Synth.cpp`
- `src/audio/Mt32Synth.hpp`
- `src/core/AudioMix.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Rewind.hpp`
- `src/core/YM2149.hpp`
- `src/gui/App.cpp`
- `src/gui/App.hpp`
- `src/gui/AppLoop.cpp`
- `src/io/Dsp56001.hpp`
- `src/io/MidiAcia.hpp`
- `src/net/HayesModem.hpp`
- `src/net/MidiRing.hpp`

## Audit Trail

- EXTRACTED: 186 (58%)
- INFERRED: 133 (42%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*