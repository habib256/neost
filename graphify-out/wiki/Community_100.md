# Community 100

> 15 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.acsiDmaTransfer()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **Patchs TOS : ce qu'ils contournent (audit du 2026-11-04)** (3 connections) — `docs/HATARI_AUTOMATION.md`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.onAcsiIrq()** (2 connections) — `src/io/Fdc.hpp`
- **.byteCount()** (2 connections) — `src/io/Acsi.hpp`
- **.setIcdOk()** (2 connections) — `src/io/Acsi.hpp`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 548](Community_548.md) (8 shared connections)
- [Community 12](Community_12.md) (7 shared connections)
- [Community 103](Community_103.md) (7 shared connections)
- [Community 37](Community_37.md) (5 shared connections)
- [Community 264](Community_264.md) (4 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 41](Community_41.md) (2 shared connections)
- [Community 185](Community_185.md) (1 shared connections)
- [Community 24](Community_24.md) (1 shared connections)
- [Community 253](Community_253.md) (1 shared connections)
- [Community 327](Community_327.md) (1 shared connections)
- [Community 88](Community_88.md) (1 shared connections)

## Source Files

- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 22 (39%)
- INFERRED: 34 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*