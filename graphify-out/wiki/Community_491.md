# Community 491

> 37 nodes

## Key Concepts

- **.getClock()** (20 connections) — `extern/moira/Moira/Moira.h`
- **willInterrupt()** (13 connections) — `src/core/Cpu68k.cpp`
- **NeostMoira** (12 connections) — `src/core/Cpu68k.cpp`
- **syncElapsed()** (11 connections) — `src/core/Cpu68k.cpp`
- **Convergence Moira ↔ WinUAE — chantier « full timing-engine » (beam-sync)** (10 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **.setClock()** (8 connections) — `src/core/Crossbar.hpp`
- **IrqMode** (7 connections) — `extern/moira/Moira/MoiraTypes.h`
- **readIrqVector()** (6 connections) — `src/core/Cpu68k.cpp`
- **Le CPU (Moira, cycle-exact)** (6 connections) — `DEV.md`
- **sync()** (5 connections) — `src/core/Cpu68k.cpp`
- **syncWithBlitter()** (5 connections) — `src/core/Cpu68k.cpp`
- **willAccessBus()** (5 connections) — `src/core/Cpu68k.cpp`
- **.disassemble()** (4 connections) — `extern/moira/Moira/Moira.h`
- **.readIrqVector()** (4 connections) — `tools/moira_bare_bench.cpp`
- **dfbBridgeWait()** (4 connections) — `src/core/Cpu68k.cpp`
- **dfbMotherboardClocks()** (4 connections) — `src/core/Cpu68k.cpp`
- **Ports, cartouches et clés** (4 connections) — `docs/IMPLEMENTED.md`
- **7. CHANTIER RESTANT (plus de deadlock, mais EL scramble en jeu)** (4 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **Patch local : instruction illégale délégable (`illegalOpcodeHook`) (2026-10-01)** (4 connections) — `extern/moira/NEOST_VENDOR.md`
- **runBlitter()** (3 connections) — `src/core/Cpu68k.cpp`
- **2. Carte des divergences (source-grounded, 3 agents — file:line des DEUX côtés)** (3 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **4. Implémenté (RAM_SLOT+IACK DÉFAUT ON depuis 2026-06-17 ; toggle via `=0`)** (3 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **Patch local : hooks d'IACK (`iackSyncBefore` / `iackSyncAfter`)** (3 connections) — `extern/moira/NEOST_VENDOR.md`
- **.Bench()** (2 connections) — `tests/crossbar_logic.cpp`
- **stoppedState()** (2 connections) — `src/core/Cpu68k.cpp`
- *... and 12 more nodes in this community*

## Relationships

- [Community 27](Community_27.md) (23 shared connections)
- [Community 125](Community_125.md) (6 shared connections)
- [Community 284](Community_284.md) (4 shared connections)
- [Community 820](Community_820.md) (3 shared connections)
- [Community 16](Community_16.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 51](Community_51.md) (2 shared connections)
- [Community 102](Community_102.md) (2 shared connections)
- [Community 133](Community_133.md) (2 shared connections)
- [Community 592](Community_592.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 26](Community_26.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/IMPLEMENTED.md`
- `docs/MOIRA_WINUAE_CONVERGENCE.md`
- `extern/moira/Moira/Moira.h`
- `extern/moira/Moira/MoiraTypes.h`
- `extern/moira/NEOST_VENDOR.md`
- `src/core/Cpu68k.cpp`
- `src/core/Crossbar.hpp`
- `tests/crossbar_logic.cpp`
- `tools/moira_bare_bench.cpp`

## Audit Trail

- EXTRACTED: 64 (54%)
- INFERRED: 55 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*