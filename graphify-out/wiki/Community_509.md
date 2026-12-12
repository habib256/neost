# Community 509

> 97 nodes

## Key Concepts

- **.write16()** (66 connections) — `src/core/Bus.hpp`
- **.write8()** (48 connections) — `src/core/Bus.hpp`
- **machineHas68030()** (46 connections) — `src/core/MachineType.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **.read16()** (29 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **.normalizeAddress()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **.busFault()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.peek8()** (17 connections) — `src/core/Bus.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.read32()** (16 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (14 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (14 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- *... and 72 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (94 shared connections)
- [Community 9](Community_9.md) (55 shared connections)
- [Community 87](Community_87.md) (40 shared connections)
- [Community 10](Community_10.md) (16 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 127](Community_127.md) (12 shared connections)
- [Community 71](Community_71.md) (12 shared connections)
- [Community 475](Community_475.md) (12 shared connections)
- [Community 117](Community_117.md) (10 shared connections)
- [Community 141](Community_141.md) (7 shared connections)
- [Community 487](Community_487.md) (7 shared connections)
- [Community 502](Community_502.md) (6 shared connections)

## Source Files

- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/MachineType.hpp`
- `src/gui/DebugWindows.cpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/mfp_mmio_decode_logic.cpp`
- `tests/mmio_fidelity_logic.cpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 201 (31%)
- INFERRED: 452 (69%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*