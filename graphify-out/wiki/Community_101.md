# Community 101

> 30 nodes

## Key Concepts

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
- **.recordHandshakeFromDsp()** (7 connections) — `src/core/Crossbar.hpp`
- **.toDac()** (6 connections) — `src/core/Crossbar.hpp`
- **.dspRecvConnected()** (6 connections) — `src/core/Crossbar.hpp`
- **Source** (6 connections)
- **dspSync_** (6 connections) — `src/core/Crossbar.hpp`
- **.divisorFor()** (5 connections) — `src/core/Crossbar.hpp`
- **.slotExtIn()** (5 connections) — `src/core/Crossbar.hpp`
- **.ssiRxWordStart()** (5 connections) — `src/io/Dsp56001.hpp`
- **Crossbar::dspSlots()** (5 connections) — `src/core/Crossbar.cpp`
- **.dspXmitConnected()** (4 connections) — `src/core/Crossbar.hpp`
- **.dacPush()** (3 connections) — `src/core/Crossbar.hpp`
- **gcd64()** (3 connections) — `src/core/Crossbar.cpp`
- **Clock** (3 connections)
- **DSP56001 — écarts de `dsp_cpu.c`/`dsp_core.c` corrigés d'après le manuel** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 5 more nodes in this community*

## Relationships

- [Community 262](Community_262.md) (26 shared connections)
- [Community 133](Community_133.md) (26 shared connections)
- [Community 353](Community_353.md) (7 shared connections)
- [Community 508](Community_508.md) (3 shared connections)
- [Community 235](Community_235.md) (2 shared connections)
- [Community 32](Community_32.md) (2 shared connections)
- [Community 189](Community_189.md) (1 shared connections)
- [Community 630](Community_630.md) (1 shared connections)
- [Community 298](Community_298.md) (1 shared connections)
- [Community 10](Community_10.md) (1 shared connections)
- [Community 77](Community_77.md) (1 shared connections)
- [Community 292](Community_292.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/core/Crossbar.cpp`
- `src/core/Crossbar.hpp`
- `src/io/Dsp56001.hpp`

## Audit Trail

- EXTRACTED: 67 (52%)
- INFERRED: 63 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*