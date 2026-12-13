# Community 543

> 29 nodes

## Key Concepts

- **PsgAdcTap** (21 connections) — `src/core/PsgAdcTap.hpp`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.write()** (6 connections) — `src/core/PsgAdcTap.hpp`
- **.advance()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.stepOf()** (4 connections) — `src/core/PsgAdcTap.hpp`
- **.sample()** (3 connections) — `src/core/PsgAdcTap.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **.onFalconScsiEvent()** (2 connections) — `src/io/Fdc.hpp`
- **2026-12-04 — Falcon030 : SCI et BCR du DSP, PSG dans l'ADC, appels DSP restants** (2 connections) — `CHANGELOG.md`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **YM2149** (1 connections)
- **acc_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **accN_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **dc_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **kHpfPerStep** (1 connections) — `src/core/PsgAdcTap.hpp`
- **kMaxStepsPerSample** (1 connections) — `src/core/PsgAdcTap.hpp`
- **last_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **primed_** (1 connections) — `src/core/PsgAdcTap.hpp`
- **step_** (1 connections) — `src/core/PsgAdcTap.hpp`
- *... and 4 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (7 shared connections)
- [Community 677](Community_677.md) (4 shared connections)
- [Community 28](Community_28.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 252](Community_252.md) (3 shared connections)
- [Community 499](Community_499.md) (3 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 127](Community_127.md) (1 shared connections)
- [Community 292](Community_292.md) (1 shared connections)
- [Community 6](Community_6.md) (1 shared connections)
- [Community 187](Community_187.md) (1 shared connections)
- [Community 85](Community_85.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/PsgAdcTap.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 48 (64%)
- INFERRED: 27 (36%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*