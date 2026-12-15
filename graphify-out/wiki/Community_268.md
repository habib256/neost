# Community 268

> 36 nodes

## Key Concepts

- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **13. GEMDOS HD — `GemdosHd.cpp` ↔ `gemdos.c`, `inffile.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.rdFalconNvram()** (4 connections) — `src/core/Bus.hpp`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.onFalconScsiEvent()** (3 connections) — `src/io/Fdc.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (3 connections) — `TODO.md`
- **Annexe — où sont passées les anciennes sections** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Bilan par sous-système** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 11 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (5 shared connections)
- [Community 499](Community_499.md) (5 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 474](Community_474.md) (2 shared connections)
- [Community 165](Community_165.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 241](Community_241.md) (2 shared connections)
- [Community 405](Community_405.md) (1 shared connections)
- [Community 14](Community_14.md) (1 shared connections)
- [Community 116](Community_116.md) (1 shared connections)
- [Community 52](Community_52.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 64 (76%)
- INFERRED: 20 (24%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*