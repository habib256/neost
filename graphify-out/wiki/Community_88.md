# Community 88

> 40 nodes

## Key Concepts

- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.rdFalconNvram()** (4 connections) — `src/core/Bus.hpp`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **3.4 Son — YM2149, DMA STE, Microwire** (3 connections) — `TODO.md`
- **.acsiDmaTransfer()** (2 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (2 connections) — `src/io/Fdc.hpp`
- **.onFalconScsiEvent()** (2 connections) — `src/io/Fdc.hpp`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Annexe — où sont passées les anciennes sections** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Bilan par sous-système** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 15 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (7 shared connections)
- [Community 37](Community_37.md) (7 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 175](Community_175.md) (2 shared connections)
- [Community 461](Community_461.md) (2 shared connections)
- [Community 116](Community_116.md) (1 shared connections)
- [Community 18](Community_18.md) (1 shared connections)
- [Community 24](Community_24.md) (1 shared connections)
- [Community 327](Community_327.md) (1 shared connections)
- [Community 15](Community_15.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 65 (71%)
- INFERRED: 26 (29%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*