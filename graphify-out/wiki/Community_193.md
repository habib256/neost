# Community 193

> 24 nodes

## Key Concepts

- **.runDma()** (14 connections) — `src/io/TtScsi.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **HeatPause** (5 connections) — `src/core/Bus.hpp`
- **.resetGlue()** (5 connections) — `src/core/Shifter.hpp`
- **.heatSink()** (5 connections) — `src/core/Bus.hpp`
- **Bus::resetTtIo()** (5 connections) — `src/core/Bus.cpp`
- **.reset()** (4 connections) — `src/io/TtScsi.hpp`
- **Bus** (4 connections)
- **.resetTtSccDma()** (3 connections) — `src/core/Bus.hpp`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaBytesLeft()** (2 connections) — `src/io/Ncr5380.hpp`
- **.dmaIn()** (2 connections) — `src/io/Ncr5380.hpp`
- **.endOfProcess()** (2 connections) — `src/io/Ncr5380.hpp`
- **.HeatPause()** (2 connections) — `src/core/Bus.hpp`
- **HeatMap** (2 connections)
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **.~HeatPause()** (1 connections) — `src/core/Bus.hpp`
- **saved** (1 connections) — `src/core/Bus.hpp`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 14](Community_14.md) (7 shared connections)
- [Community 184](Community_184.md) (7 shared connections)
- [Community 460](Community_460.md) (6 shared connections)
- [Community 548](Community_548.md) (5 shared connections)
- [Community 23](Community_23.md) (3 shared connections)
- [Community 185](Community_185.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 467](Community_467.md) (2 shared connections)
- [Community 88](Community_88.md) (1 shared connections)
- [Community 399](Community_399.md) (1 shared connections)
- [Community 5](Community_5.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Shifter.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 41 (51%)
- INFERRED: 39 (49%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*