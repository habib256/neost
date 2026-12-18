# Community 141

> 78 nodes

## Key Concepts

- **main()** (102 connections) — `src/headless/main_headless.cpp`
- **runDueFrames()** (45 connections) — `src/gui/AppLoop.cpp`
- **DriveSound** (28 connections) — `src/audio/DriveSound.hpp`
- **Tracer** (23 connections) — `src/core/Tracer.hpp`
- **App::midiOutApply()** (21 connections) — `src/gui/App.cpp`
- **syncConfigUi()** (19 connections) — `src/gui/AppLoop.cpp`
- **FdcSound** (13 connections) — `src/io/Fdc.hpp`
- **serialLoopbackSelfTest()** (7 connections) — `src/headless/main_headless.cpp`
- **.init()** (6 connections) — `src/audio/DriveSound.hpp`
- **.sendByte()** (6 connections) — `src/net/MidiRing.hpp`
- **.selectedFloppyInserted()** (6 connections) — `src/io/Fdc.hpp`
- **.isOpen()** (6 connections) — `src/audio/GmSynth.hpp`
- **.addStateMsg()** (5 connections) — `src/gui/App.hpp`
- **.shutdown()** (5 connections) — `src/audio/DriveSound.hpp`
- **.open()** (5 connections) — `src/core/Tracer.hpp`
- **MidiOutHost::synthAvailable()** (5 connections) — `src/audio/MidiOutHost.cpp`
- **.isOpen()** (5 connections) — `src/audio/Mt32Synth.hpp`
- **argInt()** (5 connections) — `src/headless/main_headless.cpp`
- **.onEvent()** (4 connections) — `src/audio/DriveSound.hpp`
- **.close()** (4 connections) — `src/core/Tracer.hpp`
- **.listenPort()** (4 connections) — `src/net/HayesModem.hpp`
- **.delivered()** (4 connections) — `src/audio/MidiInHost.hpp`
- **.dropped()** (4 connections) — `src/audio/MidiInHost.hpp`
- **.isOpen()** (4 connections) — `src/audio/MidiInHost.hpp`
- **.lastError()** (4 connections) — `src/audio/Mt32Synth.hpp`
- *... and 53 more nodes in this community*

## Relationships

- [Community 541](Community_541.md) (32 shared connections)
- [Community 757](Community_757.md) (18 shared connections)
- [Community 47](Community_47.md) (11 shared connections)
- [Community 56](Community_56.md) (10 shared connections)
- [Community 44](Community_44.md) (9 shared connections)
- [Community 24](Community_24.md) (8 shared connections)
- [Community 220](Community_220.md) (8 shared connections)
- [Community 10](Community_10.md) (7 shared connections)
- [Community 195](Community_195.md) (7 shared connections)
- [Community 820](Community_820.md) (7 shared connections)
- [Community 40](Community_40.md) (6 shared connections)
- [Community 650](Community_650.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/audio/DriveSound.cpp`
- `src/audio/DriveSound.hpp`
- `src/audio/GmSynth.hpp`
- `src/audio/MidiInHost.hpp`
- `src/audio/MidiOutHost.cpp`
- `src/audio/MidiOutHost.hpp`
- `src/audio/Mt32Synth.hpp`
- `src/core/Machine.hpp`
- `src/core/Tracer.cpp`
- `src/core/Tracer.hpp`
- `src/gui/App.cpp`
- `src/gui/App.hpp`
- `src/gui/AppLoop.cpp`
- `src/headless/Observe.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.hpp`
- `src/net/HayesModem.hpp`
- `src/net/MidiRing.hpp`

## Audit Trail

- EXTRACTED: 156 (48%)
- INFERRED: 170 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*