# Community 647

> 8 nodes

## Key Concepts

- **bconout_midi()** (5 connections) — `tools/run_libretro.py`
- **case_midi_hidden()** (5 connections) — `tools/run_libretro.py`
- **case_midi_loopback()** (5 connections) — `tools/run_libretro.py`
- **case_midi_out()** (5 connections) — `tools/run_libretro.py`
- **Bconout(3, b) : un octet sur le port MIDI par le BIOS.** (1 connections) — `tools/run_libretro.py`
- **MIDI OUT vers l'interface MIDI de RetroArch : note on envoyée par Bconout(3),…** (1 connections) — `tools/run_libretro.py`
- **Trames cachées de l'anticipation (son coupé) : rien ne part vers le MIDI.** (1 connections) — `tools/run_libretro.py`
- **Un octet fait le tour de l'ACIA, y compris en trame cachée.** (1 connections) — `tools/run_libretro.py`

## Relationships

- [Community 157](Community_157.md) (4 shared connections)
- [Community 646](Community_646.md) (3 shared connections)
- [Community 114](Community_114.md) (3 shared connections)

## Source Files

- `tools/run_libretro.py`

## Audit Trail

- EXTRACTED: 17 (100%)
- INFERRED: 0 (0%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*