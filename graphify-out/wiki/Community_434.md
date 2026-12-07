# Community 434

> 9 nodes

## Key Concepts

- **15. E/S : imprimante, joypads, joysticks — `Machine.cpp`, `StePads.hpp`, `JoystickInput.hpp` ↔ `psg.c`, `printer.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.readButtonsDip()** (4 connections) — `src/io/StePads.hpp`
- **.sel()** (4 connections) — `src/io/StePads.hpp`
- **.readDirections()** (3 connections) — `src/io/StePads.hpp`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fireButtons()** (2 connections) — `src/io/StePads.hpp`
- **.stickData()** (2 connections) — `src/io/StePads.hpp`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 106](Community_106.md) (5 shared connections)
- [Community 402](Community_402.md) (1 shared connections)
- [Community 93](Community_93.md) (1 shared connections)
- [Community 435](Community_435.md) (1 shared connections)
- [Community 18](Community_18.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/io/StePads.hpp`

## Audit Trail

- EXTRACTED: 14 (82%)
- INFERRED: 3 (18%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*