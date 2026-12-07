# Community 241

> 28 nodes

## Key Concepts

- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **PsgAdcTap** (21 connections) — `src/core/PsgAdcTap.hpp`
- **.runTo()** (11 connections) — `src/core/Crossbar.hpp`
- **.attachDsp()** (7 connections) — `src/core/Crossbar.hpp`
- **.notifyNext()** (7 connections) — `src/core/Crossbar.hpp`
- **.setUnitsPerSecond()** (6 connections) — `src/core/Crossbar.hpp`
- **.write()** (6 connections) — `src/core/PsgAdcTap.hpp`
- **.advance()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **.setExternalClockHz()** (4 connections) — `src/core/Crossbar.hpp`
- **.setSndintLevel()** (4 connections) — `src/io/Mfp.hpp`
- **.stepOf()** (4 connections) — `src/core/PsgAdcTap.hpp`
- **.adcSamplesPsg()** (3 connections) — `src/core/Crossbar.hpp`
- **.sample()** (3 connections) — `src/core/PsgAdcTap.hpp`
- **.setRegWriteHook()** (3 connections) — `src/core/YM2149.hpp`
- **.run()** (2 connections) — `tests/crossbar_logic.cpp`
- **2026-12-04 — Falcon030 : SCI et BCR du DSP, PSG dans l'ADC, appels DSP restants** (2 connections) — `CHANGELOG.md`
- **function** (1 connections)
- **Dsp56001** (1 connections)
- **YM2149** (1 connections)
- **acc_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **accN_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **dc_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **kHpfPerStep** (1 connections) — `src/core/PsgAdcTap.hpp`
- **kMaxStepsPerSample** (1 connections) — `src/core/PsgAdcTap.hpp`
- **last_** (1 connections) — `src/core/PsgAdcTap.hpp`
- *... and 3 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (8 shared connections)
- [Community 133](Community_133.md) (7 shared connections)
- [Community 36](Community_36.md) (6 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 28](Community_28.md) (4 shared connections)
- [Community 44](Community_44.md) (3 shared connections)
- [Community 298](Community_298.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 359](Community_359.md) (1 shared connections)
- [Community 292](Community_292.md) (1 shared connections)
- [Community 435](Community_435.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Crossbar.hpp`
- `src/core/Machine.cpp`
- `src/core/PsgAdcTap.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/crossbar_logic.cpp`

## Audit Trail

- EXTRACTED: 49 (55%)
- INFERRED: 40 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*