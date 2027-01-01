# Community 3

> 25 nodes

## Key Concepts

- **.keyEvent()** (13 connections) — `src/io/Ikbd.hpp`
- **ACIA, IKBD et MIDI — écarts voulus (ne pas réaligner)** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setJoystick()** (11 connections) — `src/io/Ikbd.hpp`
- **.debounceJoysticks()** (8 connections) — `src/io/Ikbd.hpp`
- **Ikbd::onAutoSend()** (8 connections) — `src/io/Ikbd.cpp`
- **.clockSciRx()** (7 connections) — `src/io/Ikbd.hpp`
- **.runMcu()** (7 connections) — `src/io/Ikbd.hpp`
- **.sendAutoInput()** (6 connections) — `src/io/Ikbd.hpp`
- **.restore()** (5 connections) — `tests/ikbd_held_logic.cpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Ikbd::mcuLineLow()** (4 connections) — `src/io/IkbdMcu.cpp`
- **Ikbd::mcuMouse()** (4 connections) — `src/io/IkbdMcu.cpp`
- **Ikbd::receiveMcu()** (4 connections) — `src/io/IkbdMcu.cpp`
- **.customReadDispatch()** (3 connections) — `src/io/Ikbd.hpp`
- **.sciFramingError()** (3 connections) — `src/io/Ikbd.hpp`
- **.mcuLineLow()** (2 connections) — `src/io/Ikbd.hpp`
- **.onMcuSlice()** (2 connections) — `src/io/Ikbd.hpp`
- **.keys()** (2 connections) — `tests/ikbd_output_capacity_logic.cpp`
- **.keys()** (2 connections) — `tests/ikbd_pause_logic.cpp`
- **Fenêtre « Keyboard » : le clavier ST en photo, toutes ses touches cliquables (2026-08-21)** (2 connections) — `docs/archive/CHANGELOG_0.5_et_avant.md`
- **ACIA, IKBD et MIDI — refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Held** (1 connections)
- **ACIA, IKBD et MIDI — faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **ACIA, IKBD et MIDI — écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **IKBD d'après la ROM 6301** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 7](Community_7.md) (14 shared connections)
- [Community 71](Community_71.md) (13 shared connections)
- [Community 6](Community_6.md) (13 shared connections)
- [Community 170](Community_170.md) (5 shared connections)
- [Community 899](Community_899.md) (3 shared connections)
- [Community 52](Community_52.md) (2 shared connections)
- [Community 557](Community_557.md) (2 shared connections)
- [Community 357](Community_357.md) (2 shared connections)
- [Community 25](Community_25.md) (2 shared connections)
- [Community 541](Community_541.md) (1 shared connections)
- [Community 142](Community_142.md) (1 shared connections)
- [Community 292](Community_292.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/archive/CHANGELOG_0.5_et_avant.md`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`
- `tests/ikbd_held_logic.cpp`
- `tests/ikbd_output_capacity_logic.cpp`
- `tests/ikbd_pause_logic.cpp`

## Audit Trail

- EXTRACTED: 47 (52%)
- INFERRED: 43 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*