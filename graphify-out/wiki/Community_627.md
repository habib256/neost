# Community 627

> 57 nodes

## Key Concepts

- **Cas tranchés — diagnostics de terrain** (37 connections) — `docs/CASE_STUDIES.md`
- **.runFrame()** (18 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **Passes d'audit et chasses aux bugs** (10 connections) — `docs/IMPLEMENTED.md`
- **DmaEvent** (9 connections) — `src/core/DmaSound.hpp`
- **Cœur & boot** (8 connections) — `docs/IMPLEMENTED.md`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (7 connections) — `CHANGELOG.md`
- **Vroom STE : vérifier la conduite et l'arrêt audio (2026-11-05)** (6 connections) — `docs/CASE_STUDIES.md`
- **RegEvent** (5 connections) — `src/core/YM2149.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **TOS 2.06 : la VBL écrase le contexte sur la pile temporaire (2026-11-04)** (4 connections) — `docs/CASE_STUDIES.md`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
- **.endTimeslice()** (3 connections) — `src/core/Cpu68k.hpp`
- **busHzExact()** (3 connections) — `src/core/Pacing.hpp`
- **cpuHzInt()** (3 connections) — `src/core/Pacing.hpp`
- **Les bandes de Super Hang-On : UNE trame de transitoire faisait sauter le cadre pendant 0,6 s (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **Réseau — extensions NeoST (INACTIVES par défaut, cf. `docs/EXTENSIONS.md`)** (3 connections) — `docs/IMPLEMENTED.md`
- **.addAciaWaitCycles()** (2 connections) — `src/core/Cpu68k.hpp`
- **.setWakeState()** (2 connections) — `src/core/Shifter.hpp`
- **.lastRunFrames()** (2 connections) — `src/core/Machine.hpp`
- **A34 — un seul modèle d'exécution, et les 83 verrous du cœur sont enfin classés (2026-08-28)** (2 connections) — `CHANGELOG.md`
- **Cubase Lite « figé » au chargement d'un morceau : le câble MIDI de bouclage (2026-08-21)** (2 connections) — `docs/CASE_STUDIES.md`
- **Punish Your Machine : ST Connexion sauve le MFP par impulsions de Timer A (2026-12-05)** (2 connections) — `docs/CASE_STUDIES.md`
- *... and 32 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (9 shared connections)
- [Community 20](Community_20.md) (7 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 752](Community_752.md) (4 shared connections)
- [Community 48](Community_48.md) (4 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 396](Community_396.md) (3 shared connections)
- [Community 802](Community_802.md) (2 shared connections)
- [Community 834](Community_834.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CASE_STUDIES.md`
- `docs/IMPLEMENTED.md`
- `docs/PERFORMANCE.md`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Shifter.hpp`
- `src/core/YM2149.hpp`

## Audit Trail

- EXTRACTED: 77 (49%)
- INFERRED: 80 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*