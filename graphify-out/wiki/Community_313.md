# Community 313

> 16 nodes

## Key Concepts

- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.sendKeycodeJoystick()** (8 connections) — `src/io/Ikbd.hpp`
- **.bootRom()** (7 connections) — `src/io/Ikbd.hpp`
- **.ocfIndexAtOrBefore()** (7 connections) — `src/io/Ikbd.hpp`
- **.sciWakeCleared()** (7 connections) — `src/io/Ikbd.hpp`
- **.clockSciRx()** (6 connections) — `src/io/Ikbd.hpp`
- **.scheduleKeycodePoll()** (6 connections) — `src/io/Ikbd.hpp`
- **.ocfTick()** (5 connections) — `src/io/Ikbd.hpp`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.keycodeTenths()** (4 connections) — `src/io/Ikbd.hpp`
- **.warmReset()** (4 connections) — `src/io/MidiAcia.hpp`
- **.resetHw()** (3 connections) — `src/io/Ikbd.hpp`
- **.sciFramingError()** (3 connections) — `src/io/Ikbd.hpp`
- **Ikbd::exitExeMode()** (3 connections) — `src/io/Ikbd.cpp`
- **Écarts ouverts** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 7](Community_7.md) (11 shared connections)
- [Community 125](Community_125.md) (10 shared connections)
- [Community 25](Community_25.md) (6 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 275](Community_275.md) (4 shared connections)
- [Community 464](Community_464.md) (2 shared connections)
- [Community 383](Community_383.md) (1 shared connections)
- [Community 281](Community_281.md) (1 shared connections)
- [Community 191](Community_191.md) (1 shared connections)
- [Community 334](Community_334.md) (1 shared connections)
- [Community 52](Community_52.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 31 (50%)
- INFERRED: 31 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*