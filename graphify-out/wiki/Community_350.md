# Community 350

> 68 nodes

## Key Concepts

- **testPacing()** (23 connections) — `tests/selftest_logic.cpp`
- **.runFrame()** (22 connections) — `src/core/Machine.hpp`
- **FramePacer** (17 connections) — `src/core/Pacing.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (17 connections) — `DEV.md`
- **Récits retirés de docs/IMPLEMENTED.md — cœur et vidéo (2026-06 à 2026-10)** (10 connections) — `docs/archive/IMPLEMENTED_RECITS_COEUR_VIDEO.md`
- **4. Ce qui RESTE — l'angle « précision cycle »** (10 connections) — `docs/CYCLE_ACCURACY.md`
- **.resync()** (8 connections) — `src/core/Pacing.hpp`
- **.runStep()** (8 connections) — `src/core/Pacing.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (8 connections) — `docs/archive/CHANGELOG_0.6.md`
- **10. NeoST Workstation : la RAM rapide du 68040 (2026-12-18)** (8 connections) — `docs/PERFORMANCE.md`
- **.runDue()** (7 connections) — `src/core/Pacing.hpp`
- **cpuHz()** (7 connections) — `src/core/Pacing.hpp`
- **frameMillis()** (7 connections) — `src/core/Pacing.hpp`
- **Précision cycle : modèle d'ordonnancement, constantes de datation et méthode de comparaison à Hatari** (7 connections) — `docs/CYCLE_ACCURACY.md`
- **.due()** (6 connections) — `src/core/Pacing.hpp`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **2. Le modèle d'Hatari (l'architecture cible)** (6 connections) — `docs/CYCLE_ACCURACY.md`
- **.endTimeslice()** (5 connections) — `src/core/Cpu68k.hpp`
- **.rollFrameInInstruction_()** (5 connections) — `src/core/Machine.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **cpuHzInt()** (5 connections) — `src/core/Pacing.hpp`
- **Campagne callgrind d'avant la 0.7.0 : profil de départ et fausses pistes** (5 connections) — `docs/archive/PERFORMANCE_CAMPAGNE_CALLGRIND.md`
- **.maxCatchUp()** (4 connections) — `src/core/Pacing.hpp`
- **.setSpeed()** (4 connections) — `src/core/Pacing.hpp`
- *... and 43 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (10 shared connections)
- [Community 899](Community_899.md) (9 shared connections)
- [Community 94](Community_94.md) (9 shared connections)
- [Community 505](Community_505.md) (6 shared connections)
- [Community 363](Community_363.md) (5 shared connections)
- [Community 5](Community_5.md) (5 shared connections)
- [Community 36](Community_36.md) (5 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 3](Community_3.md) (3 shared connections)
- [Community 834](Community_834.md) (3 shared connections)
- [Community 52](Community_52.md) (3 shared connections)
- [Community 38](Community_38.md) (3 shared connections)

## Source Files

- `DEV.md`
- `docs/CASE_STUDIES.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/PERFORMANCE.md`
- `docs/archive/CHANGELOG_0.6.md`
- `docs/archive/IMPLEMENTED_RECITS_COEUR_VIDEO.md`
- `docs/archive/PERFORMANCE_CAMPAGNE_CALLGRIND.md`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Shifter.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 99 (50%)
- INFERRED: 98 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*