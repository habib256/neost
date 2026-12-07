# Community 256

> 19 nodes

## Key Concepts

- **.run()** (29 connections) — `src/core/Cpu68k.hpp`
- **Convergence Moira ↔ WinUAE — chantier « full timing-engine » (beam-sync)** (10 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **testPsgOddWrite()** (6 connections) — `tests/psg_odd_write_logic.cpp`
- **.execute()** (5 connections) — `tests/fdc_timing_logic.cpp`
- **.step()** (5 connections) — `tests/blitter_rmw_logic.cpp`
- **7. CHANTIER RESTANT (plus de deadlock, mais EL scramble en jeu)** (4 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **⭐ ÉTAT COURANT (posé le 2026-08-27 — lire CECI avant tout le reste)** (4 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **.cyclesIntoInstr()** (3 connections) — `src/core/Cpu68k.hpp`
- **cpuClockForBus()** (2 connections) — `src/core/Cpu68k.cpp`
- **main()** (2 connections) — `tests/psg_odd_write_logic.cpp`
- **1. L'outil n°1 — harnais différentiel de cycles (Moira ↔ WinUAE)** (2 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **Patch local : instruction illégale délégable (`illegalOpcodeHook`) (2026-10-01)** (2 connections) — `extern/moira/NEOST_VENDOR.md`
- **2. Carte des divergences (source-grounded, 3 agents — file:line des DEUX côtés)** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **3. Vérités MESURÉES cette session (corrigent la mémoire)** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **4. Implémenté (RAM_SLOT+IACK DÉFAUT ON depuis 2026-06-17 ; toggle via `=0`)** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **5. ✅ CONVERGENCE INSTRUCTION — COMPLÈTE (validée par workflow 6 classes)** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **6. ✅ FONDATION CORRIGÉE — dispatch BLOC (Enchanted Land DÉBLOQUÉ)** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **8. 🎯 PLAN D'ATTAQUE COORDONNÉ (refonte beam-sync) — pour la prochaine passe** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **(archive) Sous-problèmes d'entrée d'IRQ — désormais RAFFINEMENTS, plus des blocages** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`

## Relationships

- [Community 27](Community_27.md) (10 shared connections)
- [Community 176](Community_176.md) (4 shared connections)
- [Community 230](Community_230.md) (3 shared connections)
- [Community 51](Community_51.md) (2 shared connections)
- [Community 100](Community_100.md) (2 shared connections)
- [Community 62](Community_62.md) (2 shared connections)
- [Community 46](Community_46.md) (2 shared connections)
- [Community 415](Community_415.md) (2 shared connections)
- [Community 359](Community_359.md) (2 shared connections)
- [Community 9](Community_9.md) (1 shared connections)
- [Community 304](Community_304.md) (1 shared connections)
- [Community 170](Community_170.md) (1 shared connections)

## Source Files

- `docs/MOIRA_WINUAE_CONVERGENCE.md`
- `extern/moira/NEOST_VENDOR.md`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/psg_odd_write_logic.cpp`

## Audit Trail

- EXTRACTED: 23 (37%)
- INFERRED: 39 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*