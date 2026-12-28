# Community 140

> 42 nodes

## Key Concepts

- **Crossbar.cpp** (60 connections) — `src/core/Crossbar.cpp`
- **.slotDmaPlay()** (16 connections) — `src/core/Crossbar.hpp`
- **.dspRecvStart()** (14 connections) — `src/core/Crossbar.hpp`
- **.deliver()** (13 connections) — `src/core/Crossbar.hpp`
- **.processSlot()** (12 connections) — `src/core/Crossbar.hpp`
- **.event()** (12 connections) — `src/core/FalconTrace.hpp`
- **.sourceNeedsClock()** (11 connections) — `src/core/Crossbar.hpp`
- **.slotDspXmit()** (10 connections) — `src/core/Crossbar.hpp`
- **Crossbar::reconfigure()** (10 connections) — `src/core/Crossbar.cpp`
- **.dspXmitLoad()** (9 connections) — `src/core/Crossbar.hpp`
- **.sourceWords()** (9 connections) — `src/core/Crossbar.hpp`
- **.toDspRecv()** (9 connections) — `src/core/Crossbar.hpp`
- **.rate()** (8 connections) — `src/core/Crossbar.hpp`
- **.sourceClock()** (8 connections) — `src/core/Crossbar.hpp`
- **.playRefill()** (7 connections) — `src/core/Crossbar.hpp`
- **.recordWord()** (7 connections) — `src/core/Crossbar.hpp`
- **.destSource()** (7 connections) — `src/core/Crossbar.hpp`
- **.playHandshakeToDsp()** (7 connections) — `src/core/Crossbar.hpp`
- **.recordHandshakeFromDsp()** (7 connections) — `src/core/Crossbar.hpp`
- **.slotAdc()** (6 connections) — `src/core/Crossbar.hpp`
- **.toDac()** (6 connections) — `src/core/Crossbar.hpp`
- **.toRecord()** (6 connections) — `src/core/Crossbar.hpp`
- **.dspRecvConnected()** (6 connections) — `src/core/Crossbar.hpp`
- **Source** (6 connections)
- **dspSync_** (6 connections) — `src/core/Crossbar.hpp`
- *... and 17 more nodes in this community*

## Relationships

- [Community 133](Community_133.md) (50 shared connections)
- [Community 389](Community_389.md) (18 shared connections)
- [Community 163](Community_163.md) (10 shared connections)
- [Community 923](Community_923.md) (6 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 154](Community_154.md) (3 shared connections)
- [Community 67](Community_67.md) (3 shared connections)
- [Community 114](Community_114.md) (2 shared connections)
- [Community 138](Community_138.md) (2 shared connections)
- [Community 292](Community_292.md) (2 shared connections)
- [Community 757](Community_757.md) (2 shared connections)
- [Community 590](Community_590.md) (2 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/core/Crossbar.cpp`
- `src/core/Crossbar.hpp`
- `src/core/FalconTrace.hpp`
- `src/io/Dsp56001.hpp`

## Audit Trail

- EXTRACTED: 127 (57%)
- INFERRED: 95 (43%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*