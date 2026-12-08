# Community 71

> 46 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **testAcsiPartitions()** (14 connections) — `tests/acsi_partitions_logic.cpp`
- **.feedByte()** (13 connections) — `src/io/Acsi.hpp`
- **testAcsiCapacityLimit()** (13 connections) — `tests/acsi_capacity_limit_logic.cpp`
- **.unmountTarget()** (12 connections) — `src/io/Acsi.hpp`
- **.mount()** (11 connections) — `src/io/Acsi.hpp`
- **testAcsiLargeBounds()** (11 connections) — `tests/acsi_large_bounds_logic.cpp`
- **.selectTarget()** (10 connections) — `src/io/Acsi.hpp`
- **testAcsiTransfer()** (10 connections) — `tests/acsi_transfer_logic.cpp`
- **Chasse aux bugs multi-agents : 9 défauts trouvés et corrigés, dont un hors bornes qui ne visait que Windows (2026-09-01)** (10 connections) — `CHANGELOG.md`
- **.replaceImage()** (9 connections) — `src/io/Acsi.hpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **.attachUltraSatan()** (7 connections) — `src/io/Acsi.hpp`
- **.readBuffer()** (7 connections) — `src/io/Acsi.hpp`
- **Ncr5380::data()** (7 connections) — `src/io/Ncr5380.cpp`
- **send()** (6 connections) — `tests/acsi_capacity_limit_logic.cpp`
- **sense()** (6 connections) — `tests/acsi_large_bounds_logic.cpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **command()** (5 connections) — `tests/acsi_large_bounds_logic.cpp`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.emulateCommand()** (3 connections) — `src/io/Acsi.hpp`
- **.executeUltraSatan()** (3 connections) — `src/io/Acsi.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- *... and 21 more nodes in this community*

## Relationships

- [Community 103](Community_103.md) (34 shared connections)
- [Community 548](Community_548.md) (20 shared connections)
- [Community 12](Community_12.md) (10 shared connections)
- [Community 460](Community_460.md) (10 shared connections)
- [Community 114](Community_114.md) (5 shared connections)
- [Community 42](Community_42.md) (4 shared connections)
- [Community 64](Community_64.md) (4 shared connections)
- [Community 18](Community_18.md) (4 shared connections)
- [Community 23](Community_23.md) (3 shared connections)
- [Community 61](Community_61.md) (3 shared connections)
- [Community 117](Community_117.md) (2 shared connections)
- [Community 47](Community_47.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/gui/App.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.cpp`
- `src/io/Ncr5380.hpp`
- `tests/acsi_capacity_limit_logic.cpp`
- `tests/acsi_large_bounds_logic.cpp`
- `tests/acsi_partitions_logic.cpp`
- `tests/acsi_transfer_logic.cpp`

## Audit Trail

- EXTRACTED: 73 (38%)
- INFERRED: 118 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*