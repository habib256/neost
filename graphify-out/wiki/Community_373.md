# Community 373

> 12 nodes

## Key Concepts

- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.bootRom()** (8 connections) — `src/io/Ikbd.hpp`
- **.clockSciRx()** (7 connections) — `src/io/Ikbd.hpp`
- **Ikbd::removeMcu()** (5 connections) — `src/io/IkbdMcu.cpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.mcuClock()** (3 connections) — `src/io/Ikbd.hpp`
- **.sciFramingError()** (3 connections) — `src/io/Ikbd.hpp`
- **.clockBcd()** (3 connections) — `src/io/Ikbd.hpp`
- **Ikbd::exitExeMode()** (3 connections) — `src/io/Ikbd.cpp`
- **Écarts ouverts** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.mcuLineLow()** (2 connections) — `src/io/Ikbd.hpp`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 7](Community_7.md) (8 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 24](Community_24.md) (5 shared connections)
- [Community 25](Community_25.md) (3 shared connections)
- [Community 70](Community_70.md) (2 shared connections)
- [Community 200](Community_200.md) (2 shared connections)
- [Community 6](Community_6.md) (1 shared connections)
- [Community 405](Community_405.md) (1 shared connections)
- [Community 71](Community_71.md) (1 shared connections)
- [Community 268](Community_268.md) (1 shared connections)
- [Community 447](Community_447.md) (1 shared connections)
- [Community 10](Community_10.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`

## Audit Trail

- EXTRACTED: 21 (50%)
- INFERRED: 21 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*