# Community 3

> 59 nodes

## Key Concepts

- **.hardReset()** (58 connections) — `src/core/Machine.hpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (23 connections) — `CHANGELOG.md`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Vidéo (Shifter)** (15 connections) — `docs/IMPLEMENTED.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addPsgWaitCycles()** (8 connections) — `src/core/Cpu68k.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **.peripheralReset()** (7 connections) — `src/core/Bus.hpp`
- **.resetNova()** (7 connections) — `src/core/Bus.hpp`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **5. PSG / YM2149 (psg.c, sound.c)** (7 connections) — `docs/HATARI_MAPPING.md`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.processIack()** (4 connections) — `src/io/Scc.hpp`
- **.reset()** (4 connections) — `src/io/Scu.hpp`
- **Refermés** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **9. CPU / cycles / ordonnanceur (cycInt.c, cycles.c, clocks_timings.c, hatari-glue.c, newcpu.c)** (4 connections) — `docs/HATARI_MAPPING.md`
- *... and 34 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (11 shared connections)
- [Community 244](Community_244.md) (10 shared connections)
- [Community 6](Community_6.md) (10 shared connections)
- [Community 13](Community_13.md) (8 shared connections)
- [Community 9](Community_9.md) (7 shared connections)
- [Community 10](Community_10.md) (7 shared connections)
- [Community 396](Community_396.md) (6 shared connections)
- [Community 20](Community_20.md) (5 shared connections)
- [Community 472](Community_472.md) (5 shared connections)
- [Community 756](Community_756.md) (5 shared connections)
- [Community 7](Community_7.md) (4 shared connections)
- [Community 27](Community_27.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 96 (41%)
- INFERRED: 140 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*