# Community 262

> 16 nodes

## Key Concepts

- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **.runTo()** (11 connections) — `src/core/Crossbar.hpp`
- **Machine::finalizeFrame_()** (8 connections) — `src/core/Machine.cpp`
- **.attachDsp()** (7 connections) — `src/core/Crossbar.hpp`
- **.notifyNext()** (7 connections) — `src/core/Crossbar.hpp`
- **.setUnitsPerSecond()** (6 connections) — `src/core/Crossbar.hpp`
- **Crossbar::reset()** (6 connections) — `src/core/Crossbar.cpp`
- **.attachSsi()** (5 connections) — `src/io/Dsp56001.hpp`
- **.setExternalClockHz()** (4 connections) — `src/core/Crossbar.hpp`
- **.adcSamplesPsg()** (3 connections) — `src/core/Crossbar.hpp`
- **onSndint** (3 connections) — `src/core/Crossbar.hpp`
- **onSoundint** (3 connections) — `src/core/Crossbar.hpp`
- **.reconfigure()** (2 connections) — `src/core/Crossbar.hpp`
- **.run()** (2 connections) — `tests/crossbar_logic.cpp`
- **function** (1 connections)
- **Dsp56001** (1 connections)

## Relationships

- [Community 133](Community_133.md) (10 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 137](Community_137.md) (7 shared connections)
- [Community 87](Community_87.md) (3 shared connections)
- [Community 298](Community_298.md) (2 shared connections)
- [Community 383](Community_383.md) (2 shared connections)
- [Community 69](Community_69.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 235](Community_235.md) (2 shared connections)
- [Community 319](Community_319.md) (1 shared connections)
- [Community 218](Community_218.md) (1 shared connections)
- [Community 97](Community_97.md) (1 shared connections)

## Source Files

- `src/core/Crossbar.cpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.cpp`
- `src/io/Dsp56001.hpp`
- `tests/crossbar_logic.cpp`

## Audit Trail

- EXTRACTED: 32 (43%)
- INFERRED: 43 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*