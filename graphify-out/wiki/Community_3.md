# Community 3

> 21 nodes

## Key Concepts

- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **.adjustMachineForTos()** (15 connections) — `src/core/Machine.hpp`
- **.setParallelJoysticks()** (6 connections) — `src/core/Machine.hpp`
- **Types de machine & mémoire** (5 connections) — `docs/IMPLEMENTED.md`
- **.parallelPortRead()** (4 connections) — `src/core/Machine.hpp`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **15. E/S : imprimante, joypads, joysticks — `Machine.cpp`, `StePads.hpp`, `JoystickInput.hpp` ↔ `psg.c`, `printer.c`** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **E/S — refermés** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **E/S — écarts voulus (ne pas réaligner)** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **TOS — Patchs TOS d'Hatari : ce qu'ils contournent (audit du 2026-11-04)** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Sondes `blankline_*` : pose et revalidation (2026-10-19 et 2026-10-20)** (2 connections) — `docs/archive/CHANGELOG_0.6.md`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **TOS — écarts voulus (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Sondes `blankline_*` : lignes masquées BLANK / NO_DE / STOP** (2 connections) — `docs/TEST_SOFTWARE.md`
- **Annexe — où sont passées les anciennes sections** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Bilan par sous-système** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **FPU — écarts voulus (ne pas réaligner)** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mode d'emploi** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **RTC — écarts voulus (ne pas réaligner)** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **TOS — écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 32](Community_32.md) (4 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 61](Community_61.md) (3 shared connections)
- [Community 587](Community_587.md) (3 shared connections)
- [Community 41](Community_41.md) (2 shared connections)
- [Community 200](Community_200.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 40](Community_40.md) (1 shared connections)
- [Community 68](Community_68.md) (1 shared connections)
- [Community 557](Community_557.md) (1 shared connections)
- [Community 541](Community_541.md) (1 shared connections)
- [Community 290](Community_290.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/TEST_SOFTWARE.md`
- `docs/archive/CHANGELOG_0.6.md`
- `src/core/Machine.hpp`

## Audit Trail

- EXTRACTED: 46 (73%)
- INFERRED: 17 (27%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*