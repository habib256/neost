# Community 632

> 105 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Cas tranchés — diagnostics de terrain** (29 connections) — `docs/CASE_STUDIES.md`
- **.runFrame()** (18 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **Passes d'audit et chasses aux bugs** (10 connections) — `docs/IMPLEMENTED.md`
- **DmaEvent** (9 connections) — `src/core/DmaSound.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (9 connections) — `CHANGELOG.md`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **.onSlice()** (8 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (8 connections) — `src/core/Blitter.cpp`
- **serialLoopbackSelfTest()** (7 connections) — `src/headless/main_headless.cpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (7 connections) — `CHANGELOG.md`
- **Cœur & boot** (7 connections) — `docs/IMPLEMENTED.md`
- **.rollFrameInInstruction_()** (6 connections) — `src/core/Machine.hpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (6 connections) — `CHANGELOG.md`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- *... and 80 more nodes in this community*

## Relationships

- [Community 653](Community_653.md) (18 shared connections)
- [Community 7](Community_7.md) (18 shared connections)
- [Community 37](Community_37.md) (17 shared connections)
- [Community 6](Community_6.md) (16 shared connections)
- [Community 10](Community_10.md) (14 shared connections)
- [Community 18](Community_18.md) (13 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 460](Community_460.md) (9 shared connections)
- [Community 130](Community_130.md) (8 shared connections)
- [Community 467](Community_467.md) (5 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 23](Community_23.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CASE_STUDIES.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Scheduler.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 181 (53%)
- INFERRED: 161 (47%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*