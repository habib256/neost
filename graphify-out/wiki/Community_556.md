# Community 556

> 80 nodes

## Key Concepts

- **.write16()** (70 connections) — `src/core/Bus.hpp`
- **.write8()** (49 connections) — `src/core/Bus.hpp`
- **.read8()** (40 connections) — `src/core/Bus.hpp`
- **.read16()** (30 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (29 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (27 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (21 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testNova()** (19 connections) — `tests/nova_logic.cpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.peekMapped8()** (17 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- *... and 55 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (95 shared connections)
- [Community 9](Community_9.md) (52 shared connections)
- [Community 696](Community_696.md) (35 shared connections)
- [Community 24](Community_24.md) (18 shared connections)
- [Community 405](Community_405.md) (18 shared connections)
- [Community 27](Community_27.md) (14 shared connections)
- [Community 81](Community_81.md) (9 shared connections)
- [Community 292](Community_292.md) (9 shared connections)
- [Community 757](Community_757.md) (8 shared connections)
- [Community 10](Community_10.md) (8 shared connections)
- [Community 54](Community_54.md) (8 shared connections)
- [Community 163](Community_163.md) (8 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HYPOTHESES_ST.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Nova.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/mfp_mmio_decode_logic.cpp`
- `tests/mmio_fidelity_logic.cpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 168 (26%)
- INFERRED: 466 (74%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*