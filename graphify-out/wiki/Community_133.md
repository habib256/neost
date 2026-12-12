# Community 133

> 180 nodes

## Key Concepts

- **Crossbar** (192 connections) — `src/core/Crossbar.hpp`
- **Crossbar.cpp** (59 connections) — `src/core/Crossbar.cpp`
- **.slotDmaPlay()** (16 connections) — `src/core/Crossbar.hpp`
- **.write8()** (16 connections) — `src/core/Crossbar.hpp`
- **.dspRecvStart()** (14 connections) — `src/core/Crossbar.hpp`
- **.deliver()** (13 connections) — `src/core/Crossbar.hpp`
- **.runTo()** (13 connections) — `src/core/Crossbar.hpp`
- **crossbarView()** (13 connections) — `src/core/DebugReport.cpp`
- **.processSlot()** (12 connections) — `src/core/Crossbar.hpp`
- **.render()** (11 connections) — `src/core/Crossbar.hpp`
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
- *... and 155 more nodes in this community*

## Relationships

- [Community 179](Community_179.md) (9 shared connections)
- [Community 292](Community_292.md) (7 shared connections)
- [Community 128](Community_128.md) (7 shared connections)
- [Community 557](Community_557.md) (6 shared connections)
- [Community 321](Community_321.md) (6 shared connections)
- [Community 142](Community_142.md) (6 shared connections)
- [Community 163](Community_163.md) (5 shared connections)
- [Community 218](Community_218.md) (4 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 42](Community_42.md) (4 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 630](Community_630.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/FALCON_BRINGUP.md`
- `src/core/Bus.hpp`
- `src/core/Crossbar.cpp`
- `src/core/Crossbar.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/io/Dsp56001.hpp`
- `src/io/Ikbd.hpp`
- `tests/crossbar_logic.cpp`

## Audit Trail

- EXTRACTED: 299 (63%)
- INFERRED: 177 (37%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*