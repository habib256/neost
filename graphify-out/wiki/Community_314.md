# Community 314

> 16 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.isWrite()** (4 connections) — `src/io/Acsi.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **Patchs TOS : ce qu'ils contournent (audit du 2026-11-04)** (3 connections) — `docs/HATARI_AUTOMATION.md`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.byteCount()** (2 connections) — `src/io/Acsi.hpp`
- **.setIcdOk()** (2 connections) — `src/io/Acsi.hpp`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 103](Community_103.md) (10 shared connections)
- [Community 12](Community_12.md) (8 shared connections)
- [Community 548](Community_548.md) (5 shared connections)
- [Community 206](Community_206.md) (4 shared connections)
- [Community 51](Community_51.md) (3 shared connections)
- [Community 555](Community_555.md) (2 shared connections)
- [Community 735](Community_735.md) (2 shared connections)
- [Community 292](Community_292.md) (1 shared connections)
- [Community 462](Community_462.md) (1 shared connections)
- [Community 7](Community_7.md) (1 shared connections)
- [Community 253](Community_253.md) (1 shared connections)
- [Community 273](Community_273.md) (1 shared connections)

## Source Files

- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 22 (37%)
- INFERRED: 37 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*