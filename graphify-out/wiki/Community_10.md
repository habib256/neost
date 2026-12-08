# Community 10

> 202 nodes

## Key Concepts

- **Machine** (360 connections) — `src/core/Machine.hpp`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **App::cdRomApply()** (13 connections) — `src/gui/App.cpp`
- **SessionConfig** (12 connections) — `src/core/Machine.hpp`
- **string** (12 connections)
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.changeScsiCdRom()** (9 connections) — `src/core/Machine.hpp`
- **CdAudioRoute** (7 connections) — `src/core/Machine.hpp`
- **.setTtRingIndicator()** (7 connections) — `src/core/Machine.hpp`
- **.syncDsp()** (7 connections) — `src/core/Machine.hpp`
- **.isCdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **Machine::beginFrame_()** (7 connections) — `src/core/Machine.cpp`
- **.cdAudioRouteNamed()** (7 connections) — `src/core/Machine.hpp`
- **.connectIdeCdRom()** (7 connections) — `src/core/Machine.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.armCrossbar()** (6 connections) — `src/core/Machine.hpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **Machine::applyDspReset()** (6 connections) — `src/core/Machine.cpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **.loadDisk()** (6 connections) — `src/core/Machine.hpp`
- **.abortParked_()** (5 connections) — `src/core/Machine.hpp`
- **.changeIdeCdRom()** (5 connections) — `src/core/Machine.hpp`
- **.disconnectScsiCdRom()** (5 connections) — `src/core/Machine.hpp`
- **Machine::powerOnDsp()** (5 connections) — `src/core/Machine.cpp`
- *... and 177 more nodes in this community*

## Relationships

- [Community 292](Community_292.md) (68 shared connections)
- [Community 214](Community_214.md) (25 shared connections)
- [Community 87](Community_87.md) (17 shared connections)
- [Community 13](Community_13.md) (16 shared connections)
- [Community 296](Community_296.md) (15 shared connections)
- [Community 59](Community_59.md) (14 shared connections)
- [Community 6](Community_6.md) (12 shared connections)
- [Community 503](Community_503.md) (9 shared connections)
- [Community 548](Community_548.md) (9 shared connections)
- [Community 189](Community_189.md) (8 shared connections)
- [Community 587](Community_587.md) (7 shared connections)
- [Community 61](Community_61.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/TT_BRINGUP.md`
- `src/core/Bus.hpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/YM2149.hpp`
- `src/gui/App.cpp`
- `src/io/CdRom.hpp`
- `src/io/Dsp56001.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 423 (75%)
- INFERRED: 141 (25%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*