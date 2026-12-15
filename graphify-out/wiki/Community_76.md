# Community 76

> 89 nodes

## Key Concepts

- **Cas tranchés — diagnostics de terrain** (33 connections) — `docs/CASE_STUDIES.md`
- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **.runFrame()** (17 connections) — `src/core/Machine.hpp`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **.onHbl()** (9 connections) — `src/core/Machine.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.applyHpfStereo()** (7 connections) — `src/core/DmaSound.hpp`
- **.armFrameEnd()** (7 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (7 connections) — `src/core/DmaSound.hpp`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **DmaSound::onFetchEvent()** (7 connections) — `src/core/DmaSound.cpp`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.peripheralReset()** (6 connections) — `src/core/Bus.hpp`
- **.fifoRefill()** (6 connections) — `src/core/DmaSound.hpp`
- **DmaSound::resbReset()** (6 connections) — `src/core/DmaSound.cpp`
- **P2 — Datation d'événements localisée** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **5. PSG / YM2149 (psg.c, sound.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- *... and 64 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (16 shared connections)
- [Community 230](Community_230.md) (15 shared connections)
- [Community 10](Community_10.md) (15 shared connections)
- [Community 7](Community_7.md) (14 shared connections)
- [Community 14](Community_14.md) (11 shared connections)
- [Community 6](Community_6.md) (10 shared connections)
- [Community 193](Community_193.md) (10 shared connections)
- [Community 175](Community_175.md) (8 shared connections)
- [Community 28](Community_28.md) (6 shared connections)
- [Community 319](Community_319.md) (5 shared connections)
- [Community 455](Community_455.md) (5 shared connections)
- [Community 396](Community_396.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CASE_STUDIES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `docs/archive/steem-4.2.1/mfp_cpu_blitter.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scu.hpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 146 (47%)
- INFERRED: 164 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*