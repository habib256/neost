# Community 502

> 12 nodes

## Key Concepts

- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **10. GEMDOS HD / cartouche / RTC / SCU / joysticks (gemdos.c, cart.c, rtc.c, scu_vme.c, joy.c)** (8 connections) — `docs/HATARI_MAPPING.md`
- **.peripheralReset()** (6 connections) — `src/core/Bus.hpp`
- **3. MFP 68901 (mfp.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **9. CPU / cycles / ordonnanceur (cycInt.c, cycles.c, clocks_timings.c, hatari-glue.c, newcpu.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **USART MFP — réception (actualisé le 2026-10-18)** (4 connections) — `docs/HATARI_MAPPING.md`
- **.serialize()** (3 connections) — `src/io/GemdosHd.hpp`
- **.iackSyncAfter()** (3 connections) — `src/core/Cpu68k.cpp`
- **.onSerialTxEvent()** (2 connections) — `src/io/Mfp.hpp`
- **IKBD — cadence commune et monitoring (actualisé le 2026-10-18)** (1 connections) — `docs/HATARI_MAPPING.md`
- **IKBD — PAUSE et octet SCI engagé (actualisé le 2026-10-18)** (1 connections) — `docs/HATARI_MAPPING.md`
- **Suites de cet audit** (1 connections) — `docs/HATARI_MAPPING.md`

## Relationships

- [Community 6](Community_6.md) (6 shared connections)
- [Community 37](Community_37.md) (2 shared connections)
- [Community 7](Community_7.md) (2 shared connections)
- [Community 88](Community_88.md) (2 shared connections)
- [Community 292](Community_292.md) (2 shared connections)
- [Community 36](Community_36.md) (2 shared connections)
- [Community 41](Community_41.md) (2 shared connections)
- [Community 14](Community_14.md) (1 shared connections)
- [Community 321](Community_321.md) (1 shared connections)
- [Community 17](Community_17.md) (1 shared connections)
- [Community 284](Community_284.md) (1 shared connections)
- [Community 9](Community_9.md) (1 shared connections)

## Source Files

- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 22 (51%)
- INFERRED: 21 (49%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*