# Community 101

> 38 nodes

## Key Concepts

- **.slotDmaPlay()** (15 connections) — `src/core/Crossbar.hpp`
- **.dspRecvStart()** (14 connections) — `src/core/Crossbar.hpp`
- **.deliver()** (13 connections) — `src/core/Crossbar.hpp`
- **.processSlot()** (12 connections) — `src/core/Crossbar.hpp`
- **.sourceNeedsClock()** (11 connections) — `src/core/Crossbar.hpp`
- **Crossbar::reconfigure()** (10 connections) — `src/core/Crossbar.cpp`
- **.slotDspXmit()** (9 connections) — `src/core/Crossbar.hpp`
- **.sourceWords()** (9 connections) — `src/core/Crossbar.hpp`
- **.dspXmitLoad()** (8 connections) — `src/core/Crossbar.hpp`
- **.rate()** (8 connections) — `src/core/Crossbar.hpp`
- **.sourceClock()** (8 connections) — `src/core/Crossbar.hpp`
- **.toDspRecv()** (8 connections) — `src/core/Crossbar.hpp`
- **.destSource()** (7 connections) — `src/core/Crossbar.hpp`
- **.playHandshakeToDsp()** (7 connections) — `src/core/Crossbar.hpp`
- **.recordHandshakeFromDsp()** (7 connections) — `src/core/Crossbar.hpp`
- **.toDac()** (6 connections) — `src/core/Crossbar.hpp`
- **.dspRecvConnected()** (6 connections) — `src/core/Crossbar.hpp`
- **.hsDspShift()** (6 connections) — `src/core/Crossbar.hpp`
- **Source** (6 connections)
- **dspSync_** (6 connections) — `src/core/Crossbar.hpp`
- **.divisorFor()** (5 connections) — `src/core/Crossbar.hpp`
- **.slotExtIn()** (5 connections) — `src/core/Crossbar.hpp`
- **Crossbar::dspSlots()** (5 connections) — `src/core/Crossbar.cpp`
- **.dspXmitConnected()** (4 connections) — `src/core/Crossbar.hpp`
- **.mode16()** (4 connections) — `src/core/Crossbar.hpp`
- *... and 13 more nodes in this community*

## Relationships

- [Community 133](Community_133.md) (35 shared connections)
- [Community 87](Community_87.md) (29 shared connections)
- [Community 163](Community_163.md) (7 shared connections)
- [Community 170](Community_170.md) (3 shared connections)
- [Community 32](Community_32.md) (2 shared connections)
- [Community 167](Community_167.md) (1 shared connections)
- [Community 630](Community_630.md) (1 shared connections)
- [Community 298](Community_298.md) (1 shared connections)
- [Community 632](Community_632.md) (1 shared connections)
- [Community 237](Community_237.md) (1 shared connections)
- [Community 6](Community_6.md) (1 shared connections)
- [Community 645](Community_645.md) (1 shared connections)

## Source Files

- `src/core/Crossbar.cpp`
- `src/core/Crossbar.hpp`
- `src/io/Dsp56001.hpp`

## Audit Trail

- EXTRACTED: 82 (52%)
- INFERRED: 77 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*