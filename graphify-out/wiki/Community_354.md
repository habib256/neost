# Community 354

> 21 nodes

## Key Concepts

- **mixEmulatedFrame()** (21 connections) — `src/core/AudioMix.cpp`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **10. GEMDOS HD / cartouche / RTC / SCU / joysticks (gemdos.c, cart.c, rtc.c, scu_vme.c, joy.c)** (8 connections) — `docs/HATARI_MAPPING.md`
- **.applyHpfStereo()** (7 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (7 connections) — `src/core/Machine.hpp`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **5. PSG / YM2149 (psg.c, sound.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.clearEvents()** (4 connections) — `src/core/DmaSound.hpp`
- **.clearEvents()** (4 connections) — `src/core/YM2149.hpp`
- **.serialize()** (3 connections) — `src/io/GemdosHd.hpp`
- **P4 — Audio (registre-exactitude et chaîne STE)** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.onHbl()** (2 connections) — `src/core/DmaSound.hpp`
- **Page Sound : mixeur par source + choix MT-32 / CM-32L (2026-08-21)** (2 connections) — `CHANGELOG.md`
- **DmaSound** (1 connections)
- **YM2149** (1 connections)
- **✗ Candidats réfutés (mémo anti-faux-positifs)** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **IKBD — cadence commune et monitoring (actualisé le 2026-10-18)** (1 connections) — `docs/HATARI_MAPPING.md`
- **IKBD — PAUSE et octet SCI engagé (actualisé le 2026-10-18)** (1 connections) — `docs/HATARI_MAPPING.md`
- **Suites de cet audit** (1 connections) — `docs/HATARI_MAPPING.md`

## Relationships

- [Community 6](Community_6.md) (6 shared connections)
- [Community 151](Community_151.md) (4 shared connections)
- [Community 13](Community_13.md) (4 shared connections)
- [Community 272](Community_272.md) (4 shared connections)
- [Community 133](Community_133.md) (4 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 28](Community_28.md) (3 shared connections)
- [Community 635](Community_635.md) (3 shared connections)
- [Community 117](Community_117.md) (2 shared connections)
- [Community 62](Community_62.md) (2 shared connections)
- [Community 54](Community_54.md) (2 shared connections)
- [Community 91](Community_91.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_MAPPING.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/AudioMix.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/io/GemdosHd.hpp`

## Audit Trail

- EXTRACTED: 38 (46%)
- INFERRED: 45 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*