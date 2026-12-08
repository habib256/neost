# Community 8

> 82 nodes

## Key Concepts

- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.read16()** (27 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.normalizeAddress()** (25 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.busFault()** (19 connections) — `src/core/Bus.hpp`
- **.wide32()** (19 connections) — `src/core/Bus.hpp`
- **testFalcon040Profile()** (19 connections) — `tests/selftest_logic.cpp`
- **.read32()** (17 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.peek8()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (14 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (13 connections) — `src/core/Bus.hpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **.peekMapped8()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **usatanSelfTest()** (11 connections) — `src/headless/main_headless.cpp`
- *... and 57 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (54 shared connections)
- [Community 230](Community_230.md) (40 shared connections)
- [Community 293](Community_293.md) (28 shared connections)
- [Community 653](Community_653.md) (26 shared connections)
- [Community 10](Community_10.md) (18 shared connections)
- [Community 314](Community_314.md) (12 shared connections)
- [Community 442](Community_442.md) (11 shared connections)
- [Community 221](Community_221.md) (9 shared connections)
- [Community 27](Community_27.md) (8 shared connections)
- [Community 12](Community_12.md) (8 shared connections)
- [Community 54](Community_54.md) (8 shared connections)
- [Community 87](Community_87.md) (8 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/MachineType.hpp`
- `src/gui/DebugWindows.cpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/mfp_mmio_decode_logic.cpp`
- `tests/mmio_fidelity_logic.cpp`
- `tests/mmu_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 191 (32%)
- INFERRED: 403 (68%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*