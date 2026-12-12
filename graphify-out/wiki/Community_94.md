# Community 94

> 81 nodes

## Key Concepts

- **appInit()** (85 connections) — `src/gui/AppInit.cpp`
- **Audio** (62 connections) — `src/audio/Audio.hpp`
- **FalconAudio** (15 connections) — `src/core/AudioMix.hpp`
- **consumeMixMidiRequests()** (11 connections) — `src/gui/AppLoop.cpp`
- **drawPrinterWindow()** (10 connections) — `src/gui/PrinterWindow.cpp`
- **parseCommandLine()** (9 connections) — `src/gui/AppInit.cpp`
- **printerApply()** (8 connections) — `src/gui/PrinterWindow.cpp`
- **.start()** (7 connections) — `src/audio/Audio.hpp`
- **.setMtcRate()** (6 connections) — `src/audio/MidiOutHost.hpp`
- **.setLeadMs()** (5 connections) — `src/audio/MidiOutHost.hpp`
- **.setLatencyMs()** (5 connections) — `src/audio/Audio.hpp`
- **Mode kiosk — invariants d'implémentation (`gui/AppInit.cpp`, `gui/AppLoop.cpp`, `gui/KioskMenu.cpp`)** (5 connections) — `DEV.md`
- **Audio::Audio()** (4 connections) — `src/audio/Audio.cpp`
- **.effectiveLatencyMs()** (4 connections) — `src/audio/Audio.hpp`
- **.setDmaGate()** (4 connections) — `src/audio/Audio.hpp`
- **.setFalconSource()** (4 connections) — `src/audio/Audio.hpp`
- **.setGm()** (4 connections) — `src/audio/Audio.hpp`
- **.setMixGains()** (4 connections) — `src/audio/Audio.hpp`
- **.setMt32()** (4 connections) — `src/audio/Audio.hpp`
- **.setWriteProtect()** (4 connections) — `src/io/GemdosHd.hpp`
- **.pagePrinter()** (4 connections) — `src/core/Machine.hpp`
- **.printerModel()** (4 connections) — `src/core/Machine.hpp`
- **.setPortBDacGain()** (4 connections) — `src/core/YM2149.hpp`
- **printerPagesDefaultDir()** (4 connections) — `src/gui/PrinterWindow.cpp`
- **.printerPagesDir()** (3 connections) — `src/core/Machine.hpp`
- *... and 56 more nodes in this community*

## Relationships

- [Community 558](Community_558.md) (18 shared connections)
- [Community 54](Community_54.md) (17 shared connections)
- [Community 10](Community_10.md) (11 shared connections)
- [Community 86](Community_86.md) (9 shared connections)
- [Community 118](Community_118.md) (8 shared connections)
- [Community 65](Community_65.md) (8 shared connections)
- [Community 594](Community_594.md) (6 shared connections)
- [Community 573](Community_573.md) (5 shared connections)
- [Community 300](Community_300.md) (5 shared connections)
- [Community 359](Community_359.md) (4 shared connections)
- [Community 170](Community_170.md) (4 shared connections)
- [Community 91](Community_91.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/audio/Audio.cpp`
- `src/audio/Audio.hpp`
- `src/audio/MidiOutHost.hpp`
- `src/audio/SampleRing.hpp`
- `src/core/AudioMix.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/YM2149.hpp`
- `src/gui/AppConfig.hpp`
- `src/gui/AppInit.cpp`
- `src/gui/AppLoop.cpp`
- `src/gui/HeatMapHarness.cpp`
- `src/gui/PrinterWindow.cpp`
- `src/io/GemdosHd.hpp`

## Audit Trail

- EXTRACTED: 132 (53%)
- INFERRED: 119 (47%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*