# Community 268

> 28 nodes

## Key Concepts

- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (10 connections) — `docs/IMPLEMENTED.md`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.reset()** (3 connections) — `src/io/Mfp.hpp`
- **.syncState()** (3 connections) — `src/io/Scu.hpp`
- **.processIack()** (2 connections) — `src/io/Scc.hpp`
- **Annexe — où sont passées les anciennes sections** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Bilan par sous-système** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Lockup et les interruptions rapides du DSP56001** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Mode d'emploi** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 3 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (3 shared connections)
- [Community 85](Community_85.md) (3 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 28](Community_28.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 12](Community_12.md) (2 shared connections)
- [Community 475](Community_475.md) (1 shared connections)
- [Community 15](Community_15.md) (1 shared connections)
- [Community 193](Community_193.md) (1 shared connections)
- [Community 812](Community_812.md) (1 shared connections)
- [Community 232](Community_232.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 46 (77%)
- INFERRED: 14 (23%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*