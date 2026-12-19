# Community 273

> 47 nodes

## Key Concepts

- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **10. GEMDOS HD / cartouche / RTC / SCU / joysticks (gemdos.c, cart.c, rtc.c, scu_vme.c, joy.c)** (9 connections) — `docs/HATARI_MAPPING.md`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.peripheralReset()** (6 connections) — `src/core/Bus.hpp`
- **3. MFP 68901 (mfp.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.updateTimers()** (5 connections) — `src/io/Mfp.hpp`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.serialize()** (4 connections) — `src/io/GemdosHd.hpp`
- **9. CPU / cycles / ordonnanceur (cycInt.c, cycles.c, clocks_timings.c, hatari-glue.c, newcpu.c)** (4 connections) — `docs/HATARI_MAPPING.md`
- **USART MFP — réception (actualisé le 2026-10-18)** (4 connections) — `docs/HATARI_MAPPING.md`
- **.onFalconScsiEvent()** (3 connections) — `src/io/Fdc.hpp`
- **.syncState()** (3 connections) — `src/io/Scu.hpp`
- **.onSerialTxEvent()** (2 connections) — `src/io/Mfp.hpp`
- **Annexe — où sont passées les anciennes sections** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Verrous du cœur : verdicts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 22 more nodes in this community*

## Relationships

- [Community 71](Community_71.md) (6 shared connections)
- [Community 605](Community_605.md) (6 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 12](Community_12.md) (4 shared connections)
- [Community 545](Community_545.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 7](Community_7.md) (2 shared connections)
- [Community 292](Community_292.md) (2 shared connections)
- [Community 548](Community_548.md) (2 shared connections)
- [Community 412](Community_412.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 85](Community_85.md) (2 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 79 (71%)
- INFERRED: 33 (29%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*