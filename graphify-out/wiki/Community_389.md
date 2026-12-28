# Community 389

> 22 nodes

## Key Concepts

- **.write8()** (16 connections) — `src/core/Crossbar.hpp`
- **.frameLines()** (10 connections) — `src/core/Crossbar.hpp`
- **.attachDsp()** (7 connections) — `src/core/Crossbar.hpp`
- **.notifyNext()** (7 connections) — `src/core/Crossbar.hpp`
- **.startPlay()** (7 connections) — `src/core/Crossbar.hpp`
- **.endOfFrame()** (6 connections) — `src/core/Crossbar.hpp`
- **.recordFlush()** (6 connections) — `src/core/Crossbar.hpp`
- **.hsDspShift()** (6 connections) — `src/core/Crossbar.hpp`
- **Crossbar::reset()** (6 connections) — `src/core/Crossbar.cpp`
- **.stopRecord()** (5 connections) — `src/core/Crossbar.hpp`
- **.attachSsi()** (5 connections) — `src/io/Dsp56001.hpp`
- **.setExternalClockHz()** (4 connections) — `src/core/Crossbar.hpp`
- **.startRecord()** (4 connections) — `src/core/Crossbar.hpp`
- **.stopPlay()** (4 connections) — `src/core/Crossbar.hpp`
- **onSndint** (3 connections) — `src/core/Crossbar.hpp`
- **onSoundint** (3 connections) — `src/core/Crossbar.hpp`
- **.codecReset()** (2 connections) — `src/core/Crossbar.hpp`
- **.reconfigure()** (2 connections) — `src/core/Crossbar.hpp`
- **writeByte** (2 connections) — `src/core/Crossbar.hpp`
- **function** (1 connections)
- **Channel** (1 connections)
- **Dsp56001** (1 connections)

## Relationships

- [Community 133](Community_133.md) (19 shared connections)
- [Community 140](Community_140.md) (18 shared connections)
- [Community 154](Community_154.md) (2 shared connections)
- [Community 114](Community_114.md) (2 shared connections)
- [Community 163](Community_163.md) (2 shared connections)
- [Community 9](Community_9.md) (1 shared connections)
- [Community 237](Community_237.md) (1 shared connections)
- [Community 14](Community_14.md) (1 shared connections)
- [Community 117](Community_117.md) (1 shared connections)
- [Community 218](Community_218.md) (1 shared connections)
- [Community 67](Community_67.md) (1 shared connections)
- [Community 77](Community_77.md) (1 shared connections)

## Source Files

- `src/core/Crossbar.cpp`
- `src/core/Crossbar.hpp`
- `src/io/Dsp56001.hpp`

## Audit Trail

- EXTRACTED: 39 (49%)
- INFERRED: 40 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*