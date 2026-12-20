# Community 460

> 12 nodes

## Key Concepts

- **Bus::peripheralReset()** (15 connections) — `src/core/Bus.cpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.setTtGpipLine()** (8 connections) — `src/io/Mfp.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **.resetGlue()** (5 connections) — `src/core/Shifter.hpp`
- **Bus::resetTtIo()** (5 connections) — `src/core/Bus.cpp`
- **.reset()** (5 connections) — `src/io/TtScsi.hpp`
- **Bus::syncTtSccDmaIrq()** (4 connections) — `src/core/Bus.cpp`
- **Bus** (4 connections)
- **.resetTtSccDma()** (3 connections) — `src/core/Bus.hpp`
- **TtRtc::updateIrq()** (3 connections) — `src/io/TtRtc.cpp`

## Relationships

- [Community 102](Community_102.md) (7 shared connections)
- [Community 296](Community_296.md) (5 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 899](Community_899.md) (3 shared connections)
- [Community 247](Community_247.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 548](Community_548.md) (2 shared connections)
- [Community 593](Community_593.md) (2 shared connections)
- [Community 124](Community_124.md) (2 shared connections)
- [Community 10](Community_10.md) (1 shared connections)
- [Community 12](Community_12.md) (1 shared connections)

## Source Files

- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Shifter.hpp`
- `src/io/Mfp.hpp`
- `src/io/TtRtc.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 30 (49%)
- INFERRED: 31 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*