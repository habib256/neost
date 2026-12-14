# Community 481

> 28 nodes

## Key Concepts

- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **15. E/S : imprimante, joypads, joysticks — `Machine.cpp`, `StePads.hpp`, `JoystickInput.hpp` ↔ `psg.c`, `printer.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Annexe — où sont passées les anciennes sections** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Bilan par sous-système** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Lockup et les interruptions rapides du DSP56001** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mode d'emploi** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 3 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 15](Community_15.md) (1 shared connections)
- [Community 159](Community_159.md) (1 shared connections)
- [Community 133](Community_133.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)
- [Community 162](Community_162.md) (1 shared connections)
- [Community 232](Community_232.md) (1 shared connections)
- [Community 120](Community_120.md) (1 shared connections)
- [Community 25](Community_25.md) (1 shared connections)
- [Community 14](Community_14.md) (1 shared connections)
- [Community 79](Community_79.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`

## Audit Trail

- EXTRACTED: 46 (94%)
- INFERRED: 3 (6%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*