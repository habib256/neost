# Community 352

> 23 nodes

## Key Concepts

- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **10. GEMDOS HD / cartouche / RTC / SCU / joysticks (gemdos.c, cart.c, rtc.c, scu_vme.c, joy.c)** (7 connections) — `docs/HATARI_MAPPING.md`
- **13. GEMDOS HD — `GemdosHd.cpp` ↔ `gemdos.c`, `inffile.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.pexecBpCreated()** (4 connections) — `src/io/GemdosHd.hpp`
- **1. Bus & mémoire (ioMem.c, cpu/memory.c, stMemory.c)** (3 connections) — `docs/HATARI_MAPPING.md`
- **3. MFP 68901 (mfp.c)** (3 connections) — `docs/HATARI_MAPPING.md`
- **.setAnalog()** (2 connections) — `src/io/StePads.hpp`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **7. IKBD / ACIA / MIDI (acia.c, ikbd.c, midi.c)** (2 connections) — `docs/HATARI_MAPPING.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU 68881 — opérations et conversions (actualisé le 2026-10-18)** (1 connections) — `docs/HATARI_MAPPING.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (1 connections) — `docs/HATARI_MAPPING.md`
- **5. PSG / YM2149 (psg.c, sound.c)** (1 connections) — `docs/HATARI_MAPPING.md`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (1 connections) — `docs/HATARI_MAPPING.md`
- **8. Blitter (blitter.c)** (1 connections) — `docs/HATARI_MAPPING.md`
- **9. CPU / cycles / ordonnanceur (cycInt.c, cycles.c, clocks_timings.c, hatari-glue.c, newcpu.c)** (1 connections) — `docs/HATARI_MAPPING.md`
- **IKBD — cadence commune et monitoring (actualisé le 2026-10-18)** (1 connections) — `docs/HATARI_MAPPING.md`
- **IKBD — PAUSE et octet SCI engagé (actualisé le 2026-10-18)** (1 connections) — `docs/HATARI_MAPPING.md`
- **SCC — générateur de débit (actualisé le 2026-10-18)** (1 connections) — `docs/HATARI_MAPPING.md`
- **Suites de cet audit** (1 connections) — `docs/HATARI_MAPPING.md`
- **USART MFP — réception (actualisé le 2026-10-18)** (1 connections) — `docs/HATARI_MAPPING.md`

## Relationships

- [Community 17](Community_17.md) (1 shared connections)
- [Community 175](Community_175.md) (1 shared connections)
- [Community 106](Community_106.md) (1 shared connections)
- [Community 397](Community_397.md) (1 shared connections)
- [Community 419](Community_419.md) (1 shared connections)
- [Community 131](Community_131.md) (1 shared connections)
- [Community 508](Community_508.md) (1 shared connections)
- [Community 39](Community_39.md) (1 shared connections)
- [Community 215](Community_215.md) (1 shared connections)
- [Community 483](Community_483.md) (1 shared connections)
- [Community 232](Community_232.md) (1 shared connections)
- [Community 396](Community_396.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/io/GemdosHd.hpp`
- `src/io/StePads.hpp`

## Audit Trail

- EXTRACTED: 24 (71%)
- INFERRED: 10 (29%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*