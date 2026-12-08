# Community 133

> 169 nodes

## Key Concepts

- **Crossbar** (190 connections) — `src/core/Crossbar.hpp`
- **Crossbar.cpp** (59 connections) — `src/core/Crossbar.cpp`
- **.write8()** (16 connections) — `src/core/Crossbar.hpp`
- **.slotDmaPlay()** (15 connections) — `src/core/Crossbar.hpp`
- **.dspRecvStart()** (14 connections) — `src/core/Crossbar.hpp`
- **.deliver()** (13 connections) — `src/core/Crossbar.hpp`
- **.processSlot()** (12 connections) — `src/core/Crossbar.hpp`
- **.render()** (11 connections) — `src/core/Crossbar.hpp`
- **.runTo()** (11 connections) — `src/core/Crossbar.hpp`
- **.sourceNeedsClock()** (11 connections) — `src/core/Crossbar.hpp`
- **.frameLines()** (10 connections) — `src/core/Crossbar.hpp`
- **Crossbar::reconfigure()** (10 connections) — `src/core/Crossbar.cpp`
- **.slotDspXmit()** (9 connections) — `src/core/Crossbar.hpp`
- **.sourceWords()** (9 connections) — `src/core/Crossbar.hpp`
- **.dspXmitLoad()** (8 connections) — `src/core/Crossbar.hpp`
- **.rate()** (8 connections) — `src/core/Crossbar.hpp`
- **.sourceClock()** (8 connections) — `src/core/Crossbar.hpp`
- **.toDspRecv()** (8 connections) — `src/core/Crossbar.hpp`
- **Machine::finalizeFrame_()** (8 connections) — `src/core/Machine.cpp`
- **.notifyNext()** (7 connections) — `src/core/Crossbar.hpp`
- **.startPlay()** (7 connections) — `src/core/Crossbar.hpp`
- **.ssiTransmit()** (7 connections) — `src/io/Dsp56001.hpp`
- **.destSource()** (7 connections) — `src/core/Crossbar.hpp`
- **.playHandshakeToDsp()** (7 connections) — `src/core/Crossbar.hpp`
- **.recordHandshakeFromDsp()** (7 connections) — `src/core/Crossbar.hpp`
- *... and 144 more nodes in this community*

## Relationships

- [Community 91](Community_91.md) (9 shared connections)
- [Community 32](Community_32.md) (9 shared connections)
- [Community 292](Community_292.md) (7 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 447](Community_447.md) (6 shared connections)
- [Community 298](Community_298.md) (6 shared connections)
- [Community 550](Community_550.md) (4 shared connections)
- [Community 218](Community_218.md) (4 shared connections)
- [Community 460](Community_460.md) (4 shared connections)
- [Community 163](Community_163.md) (4 shared connections)
- [Community 604](Community_604.md) (3 shared connections)
- [Community 466](Community_466.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/FALCON_BRINGUP.md`
- `src/core/Bus.hpp`
- `src/core/Crossbar.cpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.cpp`
- `src/io/Dsp56001.hpp`
- `src/io/Ikbd.hpp`
- `tests/crossbar_logic.cpp`

## Audit Trail

- EXTRACTED: 291 (64%)
- INFERRED: 164 (36%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*