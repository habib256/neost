# Community 24

> 23 nodes

## Key Concepts

- **.writeAcsi()** (16 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (16 connections) — `src/io/Fdc.cpp`
- **.fifoPush()** (11 connections) — `src/io/Fdc.hpp`
- **.dmaRead8()** (10 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (9 connections) — `src/core/Bus.hpp`
- **.fdcSetIrq()** (9 connections) — `src/io/Fdc.hpp`
- **.dataLen()** (9 connections) — `src/io/Acsi.hpp`
- **dmaAddressMask()** (9 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.megaSteCacheFlushIfEnabled()** (7 connections) — `src/core/Bus.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.billDmaCycles()** (6 connections) — `src/io/Fdc.hpp`
- **.mediaCopyBytes()** (6 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (4 connections) — `src/io/Fdc.hpp`
- **FDC WD1772 et DMA** (4 connections) — `docs/MAME_DIVERGENCES.md`
- **.acsiDmaTransfer()** (3 connections) — `src/io/Fdc.hpp`
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **Fdc::onAcsiIrq()** (3 connections) — `src/io/Fdc.cpp`
- **dmaMaskAddressHigh()** (3 connections) — `src/io/Fdc.cpp`
- **size_t** (3 connections)
- **.onAcsiIrq()** (2 connections) — `src/io/Fdc.hpp`

## Relationships

- [Community 12](Community_12.md) (17 shared connections)
- [Community 95](Community_95.md) (13 shared connections)
- [Community 122](Community_122.md) (7 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 103](Community_103.md) (6 shared connections)
- [Community 138](Community_138.md) (5 shared connections)
- [Community 170](Community_170.md) (4 shared connections)
- [Community 548](Community_548.md) (4 shared connections)
- [Community 131](Community_131.md) (3 shared connections)
- [Community 207](Community_207.md) (2 shared connections)
- [Community 399](Community_399.md) (2 shared connections)
- [Community 23](Community_23.md) (2 shared connections)

## Source Files

- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 57 (49%)
- INFERRED: 60 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*