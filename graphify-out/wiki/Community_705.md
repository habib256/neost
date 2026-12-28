# Community 705

> 38 nodes

## Key Concepts

- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (23 connections) — `CHANGELOG.md`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **Interruptions (MFP 68901)** (12 connections) — `docs/IMPLEMENTED.md`
- **.setPrinterFile()** (10 connections) — `src/core/Machine.hpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Disque dur GEMDOS (émulation HD façon Hatari)** (7 connections) — `docs/IMPLEMENTED.md`
- **.iack()** (5 connections) — `src/io/Mfp.hpp`
- **.setStfLowPass()** (5 connections) — `src/core/YM2149.hpp`
- **filenameInvalidChar()** (5 connections) — `src/io/GemdosHd.cpp`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Blitter** (5 connections) — `docs/IMPLEMENTED.md`
- **.reset()** (4 connections) — `src/io/Mfp.hpp`
- **fsfirst_match()** (4 connections) — `src/io/GemdosHd.cpp`
- **.serialBaud()** (3 connections) — `src/io/Mfp.hpp`
- **.updateIplNow()** (2 connections) — `src/core/Cpu68k.hpp`
- **.baud()** (2 connections) — `src/net/HayesModem.cpp`
- **.serialUcr()** (2 connections) — `src/io/Mfp.hpp`
- **3. Vecteur MFP choisi trop tôt dans l'IACK** (2 connections) — `docs/archive/steem-4.2.1/mfp_cpu_blitter.md`
- **Annexe — où sont passées les anciennes sections** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Bilan par sous-système** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 13 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (9 shared connections)
- [Community 10](Community_10.md) (7 shared connections)
- [Community 151](Community_151.md) (6 shared connections)
- [Community 49](Community_49.md) (6 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 464](Community_464.md) (4 shared connections)
- [Community 593](Community_593.md) (4 shared connections)
- [Community 752](Community_752.md) (4 shared connections)
- [Community 15](Community_15.md) (3 shared connections)
- [Community 627](Community_627.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/steem-4.2.1/mfp_cpu_blitter.md`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/io/GemdosHd.cpp`
- `src/io/Mfp.hpp`
- `src/net/HayesModem.cpp`

## Audit Trail

- EXTRACTED: 72 (54%)
- INFERRED: 61 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*