# Community 505

> 82 nodes

## Key Concepts

- **La carte, point par point** (25 connections) — `docs/LIBRETRO.md`
- **Où en est le cœur** (20 connections) — `docs/LIBRETRO.md`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **AvTracker** (17 connections) — `src/core/Pacing.hpp`
- **FramingLatch** (16 connections) — `src/core/Framing.hpp`
- **Clavier, souris, joystick (ACIA 6850 / IKBD HD6301)** (12 connections) — `docs/IMPLEMENTED.md`
- **Règles de l'adaptateur** (12 connections) — `docs/LIBRETRO.md`
- **.desktopMouseMove()** (10 connections) — `src/core/Machine.hpp`
- **Face à hatariB (2026-12-03)** (10 connections) — `docs/LIBRETRO.md`
- **Libretro — carte de la frontière** (10 connections) — `docs/LIBRETRO.md`
- **.setWriteOverlay()** (9 connections) — `src/io/Acsi.hpp`
- **.armAudioClocks()** (9 connections) — `src/core/Machine.hpp`
- **retro_serialize_size()** (9 connections) — `src/libretro/neost_libretro.cpp`
- **.setOverlayOrigin()** (8 connections) — `src/io/Acsi.hpp`
- **.desktopMouse_()** (8 connections) — `src/core/Machine.hpp`
- **GemdosHd::unmount()** (8 connections) — `src/io/GemdosHd.cpp`
- **.Tt()** (7 connections) — `tests/tt_scsi_overlay_logic.cpp`
- **.peek16()** (7 connections) — `src/core/Bus.hpp`
- **Disque dur GEMDOS (émulation HD façon Hatari)** (7 connections) — `docs/IMPLEMENTED.md`
- **Comparaison des cœurs libretro** (7 connections) — `docs/LIBRETRO.md`
- **Mesures : coût d'un état face à une trame** (7 connections) — `docs/LIBRETRO.md`
- **Av** (6 connections) — `src/core/Pacing.hpp`
- **.romGemdosClock()** (6 connections) — `src/io/GemdosHd.hpp`
- **.setHostJournal()** (6 connections) — `src/io/GemdosHd.hpp`
- **.desktopLineABase_()** (6 connections) — `src/core/Machine.hpp`
- *... and 57 more nodes in this community*

## Relationships

- [Community 48](Community_48.md) (35 shared connections)
- [Community 10](Community_10.md) (21 shared connections)
- [Community 103](Community_103.md) (7 shared connections)
- [Community 290](Community_290.md) (7 shared connections)
- [Community 51](Community_51.md) (7 shared connections)
- [Community 470](Community_470.md) (6 shared connections)
- [Community 17](Community_17.md) (5 shared connections)
- [Community 541](Community_541.md) (5 shared connections)
- [Community 12](Community_12.md) (5 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 175](Community_175.md) (4 shared connections)
- [Community 70](Community_70.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/IMPLEMENTED.md`
- `docs/LIBRETRO.md`
- `src/core/Bus.hpp`
- `src/core/Framing.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/io/Acsi.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`
- `src/io/GemdosHd.hpp`
- `src/io/Ncr5380.hpp`
- `src/libretro/neost_libretro.cpp`
- `src/util/Log.cpp`
- `src/util/Log.hpp`
- `tests/tt_scsi_overlay_logic.cpp`

## Audit Trail

- EXTRACTED: 131 (45%)
- INFERRED: 160 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*