# Community 376

> 25 nodes

## Key Concepts

- **willInterrupt()** (13 connections) — `src/core/Cpu68k.cpp`
- **NeostMoira** (12 connections) — `src/core/Cpu68k.cpp`
- **Convergence Moira ↔ WinUAE — chantier « full timing-engine » (beam-sync)** (10 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **.setClock()** (8 connections) — `src/core/Crossbar.hpp`
- **Ce que NeoST attend du cœur** (7 connections) — `docs/CPU_SWAP_GATE.md`
- **La porte** (4 connections) — `docs/CPU_SWAP_GATE.md`
- **Ports, cartouches et clés** (4 connections) — `docs/IMPLEMENTED.md`
- **7. CHANTIER RESTANT (plus de deadlock, mais EL scramble en jeu)** (4 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **.coreChecksum()** (3 connections) — `src/core/Cpu68k.hpp`
- **.cyclesIntoInstr()** (3 connections) — `src/core/Cpu68k.hpp`
- **Porte d'échange du cœur 68000 (Moira de NeoST → Moira officiel)** (3 connections) — `docs/CPU_SWAP_GATE.md`
- **2. Carte des divergences (source-grounded, 3 agents — file:line des DEUX côtés)** (3 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **4. Implémenté (RAM_SLOT+IACK DÉFAUT ON depuis 2026-06-17 ; toggle via `=0`)** (3 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **Patch local : hooks d'IACK (`iackSyncBefore` / `iackSyncAfter`)** (3 connections) — `extern/moira/NEOST_VENDOR.md`
- **.Bench()** (2 connections) — `tests/crossbar_logic.cpp`
- **function** (2 connections)
- **Clé Steinberg sur le port cartouche : `CubaseDongle` (2026-08-23)** (2 connections) — `CHANGELOG.md`
- **1. L'outil n°1 — harnais différentiel de cycles (Moira ↔ WinUAE)** (2 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **Ce que la porte ne couvre pas, à rejouer à part** (1 connections) — `docs/CPU_SWAP_GATE.md`
- **Mots du bus CPU pour la vidéo** (1 connections) — `docs/CPU_SWAP_GATE.md`
- **3. Vérités MESURÉES cette session (corrigent la mémoire)** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **5. ✅ CONVERGENCE INSTRUCTION — COMPLÈTE (validée par workflow 6 classes)** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **6. ✅ FONDATION CORRIGÉE — dispatch BLOC (Enchanted Land DÉBLOQUÉ)** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **8. 🎯 PLAN D'ATTAQUE COORDONNÉ (refonte beam-sync) — pour la prochaine passe** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **(archive) Sous-problèmes d'entrée d'IRQ — désormais RAFFINEMENTS, plus des blocages** (1 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`

## Relationships

- [Community 27](Community_27.md) (10 shared connections)
- [Community 690](Community_690.md) (6 shared connections)
- [Community 764](Community_764.md) (4 shared connections)
- [Community 133](Community_133.md) (2 shared connections)
- [Community 232](Community_232.md) (2 shared connections)
- [Community 66](Community_66.md) (1 shared connections)
- [Community 299](Community_299.md) (1 shared connections)
- [Community 676](Community_676.md) (1 shared connections)
- [Community 671](Community_671.md) (1 shared connections)
- [Community 448](Community_448.md) (1 shared connections)
- [Community 802](Community_802.md) (1 shared connections)
- [Community 218](Community_218.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/IMPLEMENTED.md`
- `docs/MOIRA_WINUAE_CONVERGENCE.md`
- `extern/moira/NEOST_VENDOR.md`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `tests/crossbar_logic.cpp`

## Audit Trail

- EXTRACTED: 35 (51%)
- INFERRED: 33 (49%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*