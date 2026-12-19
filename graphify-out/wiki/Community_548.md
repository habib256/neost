# Community 548

> 153 nodes

## Key Concepts

- **Ncr5380** (96 connections) — `src/io/Ncr5380.hpp`
- **Ncr5380.cpp** (28 connections) — `src/io/Ncr5380.cpp`
- **.transferByte()** (21 connections) — `src/io/Ncr5380.hpp`
- **DebugView** (19 connections) — `src/io/Ncr5380.hpp`
- **.checkState()** (14 connections) — `src/io/Ncr5380.hpp`
- **.runDma()** (14 connections) — `src/io/TtScsi.hpp`
- **testAcsiPartitions()** (14 connections) — `tests/acsi_partitions_logic.cpp`
- **.feedByte()** (13 connections) — `src/io/Acsi.hpp`
- **testAcsiCapacityLimit()** (13 connections) — `tests/acsi_capacity_limit_logic.cpp`
- **fuzzCdRom()** (13 connections) — `tests/fuzz_devices.cpp`
- **.unmountTarget()** (12 connections) — `src/io/Acsi.hpp`
- **.writeToDisk()** (12 connections) — `src/io/Acsi.hpp`
- **.changeCdRom()** (12 connections) — `src/io/Ncr5380.hpp`
- **.mount()** (11 connections) — `src/io/Acsi.hpp`
- **testAcsiLargeBounds()** (11 connections) — `tests/acsi_large_bounds_logic.cpp`
- **.selectTarget()** (10 connections) — `src/io/Acsi.hpp`
- **.dataLength()** (10 connections) — `src/io/CdRom.hpp`
- **testAcsiTransfer()** (10 connections) — `tests/acsi_transfer_logic.cpp`
- **testCdRom()** (10 connections) — `tests/cdrom_logic.cpp`
- **Chasse aux bugs multi-agents : 9 défauts trouvés et corrigés, dont un hors bornes qui ne visait que Windows (2026-09-01)** (10 connections) — `CHANGELOG.md`
- **.replaceImage()** (9 connections) — `src/io/Acsi.hpp`
- **.dataLen()** (9 connections) — `src/io/Acsi.hpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **.changeScsiCdRom()** (9 connections) — `src/core/Machine.hpp`
- **.mountCdRom()** (8 connections) — `src/io/Ncr5380.hpp`
- *... and 128 more nodes in this community*

## Relationships

- [Community 103](Community_103.md) (41 shared connections)
- [Community 53](Community_53.md) (28 shared connections)
- [Community 172](Community_172.md) (18 shared connections)
- [Community 64](Community_64.md) (16 shared connections)
- [Community 314](Community_314.md) (11 shared connections)
- [Community 405](Community_405.md) (11 shared connections)
- [Community 800](Community_800.md) (10 shared connections)
- [Community 292](Community_292.md) (10 shared connections)
- [Community 12](Community_12.md) (5 shared connections)
- [Community 206](Community_206.md) (5 shared connections)
- [Community 303](Community_303.md) (5 shared connections)
- [Community 592](Community_592.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Machine.hpp`
- `src/core/NfHostFs.cpp`
- `src/gui/App.hpp`
- `src/io/Acsi.hpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Ncr5380.cpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.hpp`
- `tests/acsi_capacity_limit_logic.cpp`
- `tests/acsi_large_bounds_logic.cpp`
- `tests/acsi_partitions_logic.cpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/fuzz_devices.cpp`

## Audit Trail

- EXTRACTED: 255 (54%)
- INFERRED: 218 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*