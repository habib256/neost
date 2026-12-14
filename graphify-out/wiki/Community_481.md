# Community 481

> 42 nodes

## Key Concepts

- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **16. Extensions NeoST sans équivalent Hatari** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **DSP56001 — écarts de `dsp_cpu.c`/`dsp_core.c` corrigés d'après le manuel** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Annexe — où sont passées les anciennes sections** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Bilan par sous-système** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 17 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (12 shared connections)
- [Community 118](Community_118.md) (4 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 287](Community_287.md) (3 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 103](Community_103.md) (2 shared connections)
- [Community 133](Community_133.md) (2 shared connections)
- [Community 451](Community_451.md) (1 shared connections)
- [Community 85](Community_85.md) (1 shared connections)
- [Community 15](Community_15.md) (1 shared connections)
- [Community 733](Community_733.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 65 (68%)
- INFERRED: 30 (32%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*