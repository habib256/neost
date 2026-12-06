# Community 234

> 25 nodes

## Key Concepts

- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **PsgAdcTap** (21 connections) — `src/core/PsgAdcTap.hpp`
- **Machine::syncDsp()** (9 connections) — `src/core/Machine.cpp`
- **.write()** (6 connections) — `src/core/PsgAdcTap.hpp`
- **.dspCycleAt()** (5 connections) — `src/core/Machine.hpp`
- **.debugBreakHit()** (5 connections) — `src/core/Machine.hpp`
- **.advance()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **.reset()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **.breakHit()** (4 connections) — `src/io/Dsp56001.hpp`
- **.stepOf()** (4 connections) — `src/core/PsgAdcTap.hpp`
- **.adcSamplesPsg()** (3 connections) — `src/core/Crossbar.hpp`
- **.setSndintLevel()** (3 connections) — `src/io/Mfp.hpp`
- **.sample()** (3 connections) — `src/core/PsgAdcTap.hpp`
- **.setRegWriteHook()** (3 connections) — `src/core/YM2149.hpp`
- **2026-12-04 — Falcon030 : SCI et BCR du DSP, PSG dans l'ADC, appels DSP restants** (2 connections) — `CHANGELOG.md`
- **YM2149** (1 connections)
- **acc_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **accN_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **dc_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **kHpfPerStep** (1 connections) — `src/core/PsgAdcTap.hpp`
- **kMaxStepsPerSample** (1 connections) — `src/core/PsgAdcTap.hpp`
- **last_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **primed_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **step_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **ym_** (1 connections) — `src/core/PsgAdcTap.hpp`

## Relationships

- [Community 10](Community_10.md) (10 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 116](Community_116.md) (3 shared connections)
- [Community 133](Community_133.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 74](Community_74.md) (2 shared connections)
- [Community 448](Community_448.md) (2 shared connections)
- [Community 298](Community_298.md) (2 shared connections)
- [Community 37](Community_37.md) (2 shared connections)
- [Community 644](Community_644.md) (2 shared connections)
- [Community 41](Community_41.md) (2 shared connections)
- [Community 28](Community_28.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Crossbar.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/core/YM2149.hpp`
- `src/io/Dsp56001.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 44 (55%)
- INFERRED: 36 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*