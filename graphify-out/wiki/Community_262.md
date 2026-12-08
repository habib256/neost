# Community 262

> 32 nodes

## Key Concepts

- **PsgAdcTap** (21 connections) — `src/core/PsgAdcTap.hpp`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.write()** (6 connections) — `src/core/PsgAdcTap.hpp`
- **.advance()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **.reset()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **.serialize()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.stepOf()** (4 connections) — `src/core/PsgAdcTap.hpp`
- **.serializeGenerator()** (4 connections) — `src/core/YM2149.hpp`
- **.sample()** (3 connections) — `src/core/PsgAdcTap.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **StateArchive** (2 connections)
- **2026-12-04 — Falcon030 : SCI et BCR du DSP, PSG dans l'ADC, appels DSP restants** (2 connections) — `CHANGELOG.md`
- **StateArchive** (1 connections)
- **YM2149** (1 connections)
- **acc_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **accN_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **dc_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **kHpfPerStep** (1 connections) — `src/core/PsgAdcTap.hpp`
- **kMaxStepsPerSample** (1 connections) — `src/core/PsgAdcTap.hpp`
- *... and 7 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (6 shared connections)
- [Community 464](Community_464.md) (6 shared connections)
- [Community 28](Community_28.md) (5 shared connections)
- [Community 12](Community_12.md) (4 shared connections)
- [Community 61](Community_61.md) (3 shared connections)
- [Community 627](Community_627.md) (2 shared connections)
- [Community 292](Community_292.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 442](Community_442.md) (1 shared connections)
- [Community 8](Community_8.md) (1 shared connections)
- [Community 6](Community_6.md) (1 shared connections)
- [Community 296](Community_296.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/PsgAdcTap.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 51 (61%)
- INFERRED: 33 (39%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*