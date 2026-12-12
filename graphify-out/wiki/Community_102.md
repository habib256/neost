# Community 102

> 24 nodes

## Key Concepts

- **Machine::wireCrossbar()** (22 connections) — `src/core/Machine.cpp`
- **PsgAdcTap** (21 connections) — `src/core/PsgAdcTap.hpp`
- **.runTo()** (13 connections) — `src/core/Crossbar.hpp`
- **Machine::syncDsp()** (8 connections) — `src/core/Machine.cpp`
- **.dspCycleAt()** (6 connections) — `src/core/Machine.hpp`
- **.write()** (6 connections) — `src/core/PsgAdcTap.hpp`
- **.advance()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **.reset()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **Rattrapage du DSP : ce qui coûtait, ce qui a été allégé (2026-12-10)** (5 connections) — `docs/PERFORMANCE.md`
- **.stepOf()** (4 connections) — `src/core/PsgAdcTap.hpp`
- **.adcSamplesPsg()** (3 connections) — `src/core/Crossbar.hpp`
- **.setSndintLevel()** (3 connections) — `src/io/Mfp.hpp`
- **.sample()** (3 connections) — `src/core/PsgAdcTap.hpp`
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

- [Community 133](Community_133.md) (9 shared connections)
- [Community 10](Community_10.md) (7 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 128](Community_128.md) (4 shared connections)
- [Community 28](Community_28.md) (4 shared connections)
- [Community 41](Community_41.md) (3 shared connections)
- [Community 292](Community_292.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 389](Community_389.md) (2 shared connections)
- [Community 677](Community_677.md) (1 shared connections)
- [Community 359](Community_359.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `src/core/Crossbar.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 42 (49%)
- INFERRED: 43 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*