# Community 189

> 16 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **Patchs TOS : ce qu'ils contournent (audit du 2026-11-04)** (3 connections) — `docs/HATARI_AUTOMATION.md`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.byteCount()** (2 connections) — `src/io/Acsi.hpp`
- **.setIcdOk()** (2 connections) — `src/io/Acsi.hpp`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 103](Community_103.md) (12 shared connections)
- [Community 12](Community_12.md) (10 shared connections)
- [Community 82](Community_82.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 548](Community_548.md) (3 shared connections)
- [Community 117](Community_117.md) (1 shared connections)
- [Community 39](Community_39.md) (1 shared connections)
- [Community 23](Community_23.md) (1 shared connections)
- [Community 49](Community_49.md) (1 shared connections)
- [Community 18](Community_18.md) (1 shared connections)
- [Community 435](Community_435.md) (1 shared connections)
- [Community 172](Community_172.md) (1 shared connections)

## Source Files

- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 22 (38%)
- INFERRED: 36 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*