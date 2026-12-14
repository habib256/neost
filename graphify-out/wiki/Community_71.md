# Community 71

> 102 nodes

## Key Concepts

- **Blitter** (65 connections) — `src/core/Blitter.hpp`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.setBlitterLine()** (10 connections) — `src/io/Mfp.hpp`
- **.onSlice()** (9 connections) — `src/core/Blitter.hpp`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (8 connections) — `src/core/Blitter.cpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (8 connections) — `CHANGELOG.md`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.runSlice()** (6 connections) — `src/core/Blitter.hpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (6 connections) — `CHANGELOG.md`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **8. Blitter — `Blitter.cpp` ↔ `blitter.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 77 more nodes in this community*

## Relationships

- [Community 472](Community_472.md) (22 shared connections)
- [Community 405](Community_405.md) (16 shared connections)
- [Community 6](Community_6.md) (15 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 27](Community_27.md) (7 shared connections)
- [Community 165](Community_165.md) (6 shared connections)
- [Community 556](Community_556.md) (5 shared connections)
- [Community 757](Community_757.md) (4 shared connections)
- [Community 9](Community_9.md) (4 shared connections)
- [Community 636](Community_636.md) (4 shared connections)
- [Community 125](Community_125.md) (4 shared connections)
- [Community 292](Community_292.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/Scheduler.hpp`
- `src/io/Mfp.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 175 (59%)
- INFERRED: 124 (41%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*