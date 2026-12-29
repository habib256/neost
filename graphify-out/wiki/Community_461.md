# Community 461

> 28 nodes

## Key Concepts

- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **willInterrupt()** (13 connections) — `src/core/Cpu68k.cpp`
- **NeostMoira** (12 connections) — `src/core/Cpu68k.cpp`
- **Convergence Moira ↔ WinUAE — chantier « full timing-engine » (beam-sync)** (10 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **Cœur & boot** (8 connections) — `docs/IMPLEMENTED.md`
- **7. Le 68040 générique du Falcon (2026-12-05)** (7 connections) — `docs/HYPOTHESES_ST.md`
- **Le CPU (Moira, cycle-exact)** (6 connections) — `DEV.md`
- **.disassemble()** (4 connections) — `extern/moira/Moira/Moira.h`
- **Bus, bus error & cartouches de diagnostic** (4 connections) — `docs/IMPLEMENTED.md`
- **Ports, cartouches et clés** (4 connections) — `docs/IMPLEMENTED.md`
- **Validé** (4 connections) — `docs/IMPLEMENTED.md`
- **7. CHANTIER RESTANT (plus de deadlock, mais EL scramble en jeu)** (4 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **.endTimeslice()** (3 connections) — `src/core/Cpu68k.hpp`
- **2. Carte des divergences (source-grounded, 3 agents — file:line des DEUX côtés)** (3 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **4. Implémenté (RAM_SLOT+IACK DÉFAUT ON depuis 2026-06-17 ; toggle via `=0`)** (3 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **Patch local : hooks d'IACK (`iackSyncBefore` / `iackSyncAfter`)** (3 connections) — `extern/moira/NEOST_VENDOR.md`
- **.addAciaWaitCycles()** (2 connections) — `src/core/Cpu68k.hpp`
- **.supervisor()** (2 connections) — `src/core/Cpu68k.hpp`
- **Clé Steinberg sur le port cartouche : `CubaseDongle` (2026-08-23)** (2 connections) — `CHANGELOG.md`
- **FPU MC68881** (2 connections) — `docs/IMPLEMENTED.md`
- **1. L'outil n°1 — harnais différentiel de cycles (Moira ↔ WinUAE)** (2 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **Rechargement du compteur pendant VSYNC (2026-11-15)** (1 connections) — `docs/IMPLEMENTED.md`
- **Réveil STOP avec HBL préarmée (2026-11-15)** (1 connections) — `docs/IMPLEMENTED.md`
- **3. Vérités MESURÉES cette session (corrigent la mémoire)** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **5. ✅ CONVERGENCE INSTRUCTION — COMPLÈTE (validée par workflow 6 classes)** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- *... and 3 more nodes in this community*

## Relationships

- [Community 27](Community_27.md) (10 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 418](Community_418.md) (4 shared connections)
- [Community 100](Community_100.md) (3 shared connections)
- [Community 26](Community_26.md) (3 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 174](Community_174.md) (3 shared connections)
- [Community 16](Community_16.md) (2 shared connections)
- [Community 98](Community_98.md) (2 shared connections)
- [Community 232](Community_232.md) (2 shared connections)
- [Community 66](Community_66.md) (1 shared connections)
- [Community 684](Community_684.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MOIRA_WINUAE_CONVERGENCE.md`
- `extern/moira/Moira/Moira.h`
- `extern/moira/NEOST_VENDOR.md`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`

## Audit Trail

- EXTRACTED: 45 (49%)
- INFERRED: 47 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*