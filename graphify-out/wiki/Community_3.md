# Community 3

> 50 nodes

## Key Concepts

- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Vidéo (Shifter)** (15 connections) — `docs/IMPLEMENTED.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **10. GEMDOS HD / cartouche / RTC / SCU / joysticks (gemdos.c, cart.c, rtc.c, scu_vme.c, joy.c)** (9 connections) — `docs/HATARI_MAPPING.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **.peripheralReset()** (7 connections) — `src/core/Bus.hpp`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.serialize()** (4 connections) — `src/io/GemdosHd.hpp`
- **9. CPU / cycles / ordonnanceur (cycInt.c, cycles.c, clocks_timings.c, hatari-glue.c, newcpu.c)** (4 connections) — `docs/HATARI_MAPPING.md`
- **USART MFP — réception (actualisé le 2026-10-18)** (4 connections) — `docs/HATARI_MAPPING.md`
- **Audit de cartographie Hatari ↔ NeoST — tables du 2026-07-08 (archive)** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **docs/HATARI_DIVERGENCES.md** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Refermés** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.onSerialTxEvent()** (2 connections) — `src/io/Mfp.hpp`
- **Commentaires code (signalés au passage)** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **DEV.md** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Annexe — où sont passées les anciennes sections** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 25 more nodes in this community*

## Relationships

- [Community 244](Community_244.md) (7 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 7](Community_7.md) (4 shared connections)
- [Community 396](Community_396.md) (4 shared connections)
- [Community 802](Community_802.md) (4 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 5](Community_5.md) (3 shared connections)
- [Community 505](Community_505.md) (3 shared connections)
- [Community 171](Community_171.md) (3 shared connections)
- [Community 232](Community_232.md) (3 shared connections)
- [Community 125](Community_125.md) (3 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Machine.cpp`
- `src/core/Shifter.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 79 (60%)
- INFERRED: 52 (40%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*