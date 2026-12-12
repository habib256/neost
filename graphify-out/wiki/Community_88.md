# Community 88

> 39 nodes

## Key Concepts

- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **16. Extensions NeoST sans équivalent Hatari** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **3.4 Son — YM2149, DMA STE, Microwire** (3 connections) — `TODO.md`
- **Annexe — où sont passées les anciennes sections** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Verrous du cœur : verdicts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Bilan par sous-système** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 14 more nodes in this community*

## Relationships

- [Community 18](Community_18.md) (6 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 205](Community_205.md) (3 shared connections)
- [Community 12](Community_12.md) (3 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 214](Community_214.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 594](Community_594.md) (2 shared connections)
- [Community 20](Community_20.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 114](Community_114.md) (2 shared connections)
- [Community 321](Community_321.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Cpu68k.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 63 (69%)
- INFERRED: 28 (31%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*