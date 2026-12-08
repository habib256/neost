# Community 304

> 11 nodes

## Key Concepts

- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.setTtGpipLine()** (8 connections) — `src/io/Mfp.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **Bus::resetTtIo()** (5 connections) — `src/core/Bus.cpp`
- **Bus::syncTtSccDmaIrq()** (4 connections) — `src/core/Bus.cpp`
- **.reset()** (4 connections) — `src/io/TtScsi.hpp`
- **Bus** (4 connections)
- **.resetTtSccDma()** (3 connections) — `src/core/Bus.hpp`
- **TtRtc::updateIrq()** (3 connections) — `src/io/TtRtc.cpp`

## Relationships

- [Community 14](Community_14.md) (9 shared connections)
- [Community 503](Community_503.md) (6 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 553](Community_553.md) (3 shared connections)
- [Community 185](Community_185.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 548](Community_548.md) (2 shared connections)
- [Community 243](Community_243.md) (2 shared connections)
- [Community 124](Community_124.md) (2 shared connections)
- [Community 10](Community_10.md) (1 shared connections)
- [Community 12](Community_12.md) (1 shared connections)
- [Community 88](Community_88.md) (1 shared connections)

## Source Files

- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/io/Mfp.hpp`
- `src/io/TtRtc.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 25 (45%)
- INFERRED: 30 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*