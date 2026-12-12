# Community 408

> 24 nodes

## Key Concepts

- **PsgAdcTap** (21 connections) — `src/core/PsgAdcTap.hpp`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.write()** (6 connections) — `src/core/PsgAdcTap.hpp`
- **.advance()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **.rdFalconNvram()** (4 connections) — `src/core/Bus.hpp`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.stepOf()** (4 connections) — `src/core/PsgAdcTap.hpp`
- **.sample()** (3 connections) — `src/core/PsgAdcTap.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (3 connections) — `TODO.md`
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

- [Community 481](Community_481.md) (5 shared connections)
- [Community 12](Community_12.md) (5 shared connections)
- [Community 28](Community_28.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 499](Community_499.md) (3 shared connections)
- [Community 91](Community_91.md) (1 shared connections)
- [Community 292](Community_292.md) (1 shared connections)
- [Community 303](Community_303.md) (1 shared connections)
- [Community 65](Community_65.md) (1 shared connections)
- [Community 14](Community_14.md) (1 shared connections)
- [Community 116](Community_116.md) (1 shared connections)
- [Community 18](Community_18.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 41 (62%)
- INFERRED: 25 (38%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*