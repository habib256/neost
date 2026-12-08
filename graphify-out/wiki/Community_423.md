# Community 423

> 13 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 103](Community_103.md) (14 shared connections)
- [Community 12](Community_12.md) (12 shared connections)
- [Community 548](Community_548.md) (7 shared connections)
- [Community 88](Community_88.md) (5 shared connections)
- [Community 23](Community_23.md) (2 shared connections)
- [Community 253](Community_253.md) (1 shared connections)
- [Community 117](Community_117.md) (1 shared connections)
- [Community 39](Community_39.md) (1 shared connections)
- [Community 10](Community_10.md) (1 shared connections)
- [Community 191](Community_191.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 20 (33%)
- INFERRED: 40 (67%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*