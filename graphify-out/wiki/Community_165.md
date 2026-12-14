# Community 165

> 67 nodes

## Key Concepts

- **.hardReset()** (62 connections) — `src/core/Machine.hpp`
- **PsgAdcTap** (21 connections) — `src/core/PsgAdcTap.hpp`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **10. GEMDOS HD / cartouche / RTC / SCU / joysticks (gemdos.c, cart.c, rtc.c, scu_vme.c, joy.c)** (9 connections) — `docs/HATARI_MAPPING.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdMfp()** (7 connections) — `src/core/Bus.hpp`
- **.resetNova()** (7 connections) — `src/core/Bus.hpp`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.peripheralReset()** (6 connections) — `src/core/Bus.hpp`
- **.wrMfp()** (6 connections) — `src/core/Bus.hpp`
- **.write()** (6 connections) — `src/core/PsgAdcTap.hpp`
- **5. PSG / YM2149 (psg.c, sound.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **9. CPU / cycles / ordonnanceur (cycInt.c, cycles.c, clocks_timings.c, hatari-glue.c, newcpu.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.advance()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **.reset()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.stepOf()** (4 connections) — `src/core/PsgAdcTap.hpp`
- **.reset()** (4 connections) — `src/io/Scu.hpp`
- **Faux positifs** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 42 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (14 shared connections)
- [Community 14](Community_14.md) (12 shared connections)
- [Community 10](Community_10.md) (11 shared connections)
- [Community 24](Community_24.md) (9 shared connections)
- [Community 556](Community_556.md) (7 shared connections)
- [Community 451](Community_451.md) (7 shared connections)
- [Community 136](Community_136.md) (7 shared connections)
- [Community 71](Community_71.md) (6 shared connections)
- [Community 27](Community_27.md) (6 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 85](Community_85.md) (5 shared connections)
- [Community 49](Community_49.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 110 (47%)
- INFERRED: 125 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*