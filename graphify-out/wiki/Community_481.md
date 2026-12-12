# Community 481

> 55 nodes

## Key Concepts

- **.hardReset()** (58 connections) — `src/core/Machine.hpp`
- **.reconfigure()** (54 connections) — `src/core/Machine.hpp`
- **.reset()** (52 connections) — `src/core/Machine.hpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (21 connections) — `CHANGELOG.md`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (10 connections) — `docs/IMPLEMENTED.md`
- **.setMegaSteSpeed()** (9 connections) — `src/core/Cpu68k.hpp`
- **.reset()** (9 connections) — `src/core/DmaSound.hpp`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.syncPrinterLine_()** (8 connections) — `src/core/Machine.hpp`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **.megaSteReset()** (6 connections) — `src/core/Bus.hpp`
- **.wrMsteCtl()** (5 connections) — `src/core/Bus.hpp`
- **.abortParked_()** (5 connections) — `src/core/Machine.hpp`
- **.reset()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.megaSteCacheFlush()** (4 connections) — `src/core/Bus.hpp`
- **.powerOnDsp()** (4 connections) — `src/core/Machine.hpp`
- **.CpuRig()** (4 connections) — `tests/fdc_timing_logic.cpp`
- *... and 30 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (21 shared connections)
- [Community 6](Community_6.md) (15 shared connections)
- [Community 594](Community_594.md) (14 shared connections)
- [Community 14](Community_14.md) (12 shared connections)
- [Community 9](Community_9.md) (11 shared connections)
- [Community 27](Community_27.md) (10 shared connections)
- [Community 71](Community_71.md) (8 shared connections)
- [Community 25](Community_25.md) (8 shared connections)
- [Community 467](Community_467.md) (8 shared connections)
- [Community 13](Community_13.md) (7 shared connections)
- [Community 408](Community_408.md) (6 shared connections)
- [Community 20](Community_20.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`
- `tests/fdc_timing_logic.cpp`

## Audit Trail

- EXTRACTED: 104 (33%)
- INFERRED: 210 (67%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*