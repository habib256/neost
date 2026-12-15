# Community 360

> 30 nodes

## Key Concepts

- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **PsgAdcTap** (21 connections) — `src/core/PsgAdcTap.hpp`
- **.runTo()** (13 connections) — `src/core/Crossbar.hpp`
- **Machine::syncDsp()** (9 connections) — `src/core/Machine.cpp`
- **.attachDsp()** (7 connections) — `src/core/Crossbar.hpp`
- **.dspCycleAt()** (6 connections) — `src/core/Machine.hpp`
- **.write()** (6 connections) — `src/core/PsgAdcTap.hpp`
- **.attachSsi()** (5 connections) — `src/io/Dsp56001.hpp`
- **.advance()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **.reset()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **Rattrapage du DSP : ce qui coûtait, ce qui a été allégé (2026-12-10)** (5 connections) — `docs/PERFORMANCE.md`
- **.nextEvent()** (4 connections) — `src/core/Crossbar.hpp`
- **.stepOf()** (4 connections) — `src/core/PsgAdcTap.hpp`
- **.adcSamplesPsg()** (3 connections) — `src/core/Crossbar.hpp`
- **.sample()** (3 connections) — `src/core/PsgAdcTap.hpp`
- **Interpréteur du DSP et compilation guidée par profil (2026-12-10)** (3 connections) — `docs/PERFORMANCE.md`
- **.run()** (2 connections) — `tests/crossbar_logic.cpp`
- **2026-12-04 — Falcon030 : SCI et BCR du DSP, PSG dans l'ADC, appels DSP restants** (2 connections) — `CHANGELOG.md`
- **function** (1 connections)
- **Dsp56001** (1 connections)
- **YM2149** (1 connections)
- **acc_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **accN_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **dc_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **kHpfPerStep** (1 connections) — `src/core/PsgAdcTap.hpp`
- *... and 5 more nodes in this community*

## Relationships

- [Community 133](Community_133.md) (13 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 193](Community_193.md) (4 shared connections)
- [Community 128](Community_128.md) (4 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 28](Community_28.md) (3 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 541](Community_541.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 236](Community_236.md) (2 shared connections)
- [Community 87](Community_87.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `src/core/Crossbar.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/io/Dsp56001.hpp`
- `tests/crossbar_logic.cpp`

## Audit Trail

- EXTRACTED: 51 (50%)
- INFERRED: 50 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*