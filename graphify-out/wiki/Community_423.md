# Community 423

> 67 nodes

## Key Concepts

- **.write8()** (51 connections) — `src/core/Bus.hpp`
- **.read8()** (43 connections) — `src/core/Bus.hpp`
- **.read16()** (34 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (31 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (30 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (29 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.wide32()** (24 connections) — `src/core/Bus.hpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (22 connections) — `src/core/Bus.hpp`
- **.read32()** (21 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **testNova()** (19 connections) — `tests/nova_logic.cpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.busFaultN()** (16 connections) — `src/core/Bus.hpp`
- **.ramAt()** (14 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **10. NeoST Workstation : la RAM rapide du 68040 (2026-12-18)** (13 connections) — `docs/PERFORMANCE.md`
- **.pokeRam8()** (12 connections) — `src/core/Bus.hpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **.novaMemorySelect()** (11 connections) — `src/core/Bus.hpp`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- *... and 42 more nodes in this community*

## Relationships

- [Community 37](Community_37.md) (50 shared connections)
- [Community 14](Community_14.md) (48 shared connections)
- [Community 605](Community_605.md) (45 shared connections)
- [Community 20](Community_20.md) (41 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 98](Community_98.md) (13 shared connections)
- [Community 795](Community_795.md) (11 shared connections)
- [Community 405](Community_405.md) (11 shared connections)
- [Community 117](Community_117.md) (9 shared connections)
- [Community 81](Community_81.md) (9 shared connections)
- [Community 221](Community_221.md) (8 shared connections)
- [Community 118](Community_118.md) (7 shared connections)

## Source Files

- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/mfp_mmio_decode_logic.cpp`
- `tests/mmio_fidelity_logic.cpp`
- `tests/mmu_logic.cpp`
- `tests/nova_logic.cpp`
- `tests/psg_reset_logic.cpp`

## Audit Trail

- EXTRACTED: 154 (26%)
- INFERRED: 430 (74%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*