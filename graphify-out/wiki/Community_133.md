# Community 133

> 187 nodes

## Key Concepts

- **Crossbar** (189 connections) — `src/core/Crossbar.hpp`
- **Crossbar.cpp** (59 connections) — `src/core/Crossbar.cpp`
- **mixEmulatedFrame()** (20 connections) — `src/core/AudioMix.cpp`
- **.write8()** (16 connections) — `src/core/Crossbar.hpp`
- **.slotDmaPlay()** (15 connections) — `src/core/Crossbar.hpp`
- **.dspRecvStart()** (14 connections) — `src/core/Crossbar.hpp`
- **.deliver()** (13 connections) — `src/core/Crossbar.hpp`
- **crossbarView()** (13 connections) — `src/core/DebugReport.cpp`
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
- **Output** (7 connections) — `src/core/Crossbar.hpp`
- **.notifyNext()** (7 connections) — `src/core/Crossbar.hpp`
- **.startPlay()** (7 connections) — `src/core/Crossbar.hpp`
- **.ssiTransmit()** (7 connections) — `src/io/Dsp56001.hpp`
- *... and 162 more nodes in this community*

## Relationships

- [Community 32](Community_32.md) (14 shared connections)
- [Community 10](Community_10.md) (7 shared connections)
- [Community 442](Community_442.md) (6 shared connections)
- [Community 292](Community_292.md) (6 shared connections)
- [Community 298](Community_298.md) (6 shared connections)
- [Community 163](Community_163.md) (6 shared connections)
- [Community 613](Community_613.md) (4 shared connections)
- [Community 218](Community_218.md) (4 shared connections)
- [Community 293](Community_293.md) (4 shared connections)
- [Community 172](Community_172.md) (4 shared connections)
- [Community 633](Community_633.md) (3 shared connections)
- [Community 630](Community_630.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `src/core/AudioMix.cpp`
- `src/core/Bus.hpp`
- `src/core/Crossbar.cpp`
- `src/core/Crossbar.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/YM2149.hpp`
- `src/io/Dsp56001.hpp`
- `tests/crossbar_logic.cpp`

## Audit Trail

- EXTRACTED: 311 (62%)
- INFERRED: 188 (38%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*