# Community 402

> 107 nodes

## Key Concepts

- **machineHas68030()** (46 connections) — `src/core/MachineType.hpp`
- **.write8()** (44 connections) — `src/core/Bus.hpp`
- **.read8()** (36 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.normalizeAddress()** (24 connections) — `src/core/Bus.hpp`
- **.read16()** (23 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (20 connections) — `src/core/Bus.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.busFault()** (17 connections) — `src/core/Bus.hpp`
- **.wide32()** (17 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.peek8()** (15 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (14 connections) — `src/core/Bus.hpp`
- **.read32()** (13 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (13 connections) — `src/core/Bus.hpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **.hostRamPtr()** (12 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (12 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- *... and 82 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (92 shared connections)
- [Community 230](Community_230.md) (43 shared connections)
- [Community 176](Community_176.md) (15 shared connections)
- [Community 62](Community_62.md) (13 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 41](Community_41.md) (13 shared connections)
- [Community 189](Community_189.md) (10 shared connections)
- [Community 221](Community_221.md) (10 shared connections)
- [Community 44](Community_44.md) (10 shared connections)
- [Community 118](Community_118.md) (8 shared connections)
- [Community 9](Community_9.md) (8 shared connections)
- [Community 161](Community_161.md) (7 shared connections)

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
- `tests/acia_odd_byte_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/mfp_mmio_decode_logic.cpp`
- `tests/mmio_fidelity_logic.cpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 223 (34%)
- INFERRED: 432 (66%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*