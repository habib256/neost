# Community 137

> 31 nodes

## Key Concepts

- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **PsgAdcTap** (21 connections) — `src/core/PsgAdcTap.hpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **Machine::syncDsp()** (9 connections) — `src/core/Machine.cpp`
- **.cdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.cdRomId()** (7 connections) — `src/io/Ncr5380.hpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **.write()** (6 connections) — `src/core/PsgAdcTap.hpp`
- **.breakHit()** (5 connections) — `src/io/Dsp56001.hpp`
- **.dspCycleAt()** (5 connections) — `src/core/Machine.hpp`
- **.debugBreakHit()** (5 connections) — `src/core/Machine.hpp`
- **.advance()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **.stepOf()** (4 connections) — `src/core/PsgAdcTap.hpp`
- **.adcSamplesPsg()** (3 connections) — `src/core/Crossbar.hpp`
- **.setSndintLevel()** (3 connections) — `src/io/Mfp.hpp`
- **.sample()** (3 connections) — `src/core/PsgAdcTap.hpp`
- **.setRegWriteHook()** (3 connections) — `src/core/YM2149.hpp`
- **.audioActive()** (2 connections) — `src/io/CdRom.hpp`
- **2026-12-04 — Falcon030 : SCI et BCR du DSP, PSG dans l'ADC, appels DSP restants** (2 connections) — `CHANGELOG.md`
- **YM2149** (1 connections)
- **acc_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **accN_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **dc_** (1 connections) — `src/core/PsgAdcTap.hpp`
- *... and 6 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (9 shared connections)
- [Community 19](Community_19.md) (7 shared connections)
- [Community 133](Community_133.md) (5 shared connections)
- [Community 41](Community_41.md) (5 shared connections)
- [Community 57](Community_57.md) (4 shared connections)
- [Community 28](Community_28.md) (4 shared connections)
- [Community 100](Community_100.md) (3 shared connections)
- [Community 53](Community_53.md) (3 shared connections)
- [Community 85](Community_85.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 160](Community_160.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Crossbar.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/core/YM2149.hpp`
- `src/io/CdRom.hpp`
- `src/io/Dsp56001.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Mfp.hpp`
- `src/io/Ncr5380.hpp`

## Audit Trail

- EXTRACTED: 58 (51%)
- INFERRED: 55 (49%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*