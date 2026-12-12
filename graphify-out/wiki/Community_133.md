# Community 133

> 176 nodes

## Key Concepts

- **Crossbar** (182 connections) — `src/core/Crossbar.hpp`
- **Crossbar.cpp** (60 connections) — `src/core/Crossbar.cpp`
- **Machine::wireCrossbar()** (22 connections) — `src/core/Machine.cpp`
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
- **.attachDsp()** (7 connections) — `src/core/Crossbar.hpp`
- **.notifyNext()** (7 connections) — `src/core/Crossbar.hpp`
- **.startPlay()** (7 connections) — `src/core/Crossbar.hpp`
- **.destSource()** (7 connections) — `src/core/Crossbar.hpp`
- **.playHandshakeToDsp()** (7 connections) — `src/core/Crossbar.hpp`
- *... and 151 more nodes in this community*

## Relationships

- [Community 128](Community_128.md) (10 shared connections)
- [Community 179](Community_179.md) (8 shared connections)
- [Community 292](Community_292.md) (7 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 594](Community_594.md) (6 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 13](Community_13.md) (4 shared connections)
- [Community 218](Community_218.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 42](Community_42.md) (4 shared connections)
- [Community 630](Community_630.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FALCON_BRINGUP.md`
- `src/core/Bus.hpp`
- `src/core/Crossbar.cpp`
- `src/core/Crossbar.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/YM2149.hpp`
- `src/io/Dsp56001.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `tests/crossbar_logic.cpp`

## Audit Trail

- EXTRACTED: 300 (62%)
- INFERRED: 187 (38%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*