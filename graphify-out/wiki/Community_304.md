# Community 304

> 57 nodes

## Key Concepts

- **.write8()** (44 connections) — `src/core/Bus.hpp`
- **.read8()** (36 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.read16()** (24 connections) — `src/core/Bus.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **Rig** (16 connections) — `tests/machine_timer_b_aer_logic.cpp`
- **.read32()** (13 connections) — `src/core/Bus.hpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **PsgResetRig** (12 connections) — `tests/psg_reset_logic.cpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **testShifterStateGeometry()** (10 connections) — `tests/shifter_state_geometry_logic.cpp`
- **testTtCiin()** (10 connections) — `tests/tt_ciin_logic.cpp`
- **testDmaSoundMmioState()** (9 connections) — `tests/dmasound_mmio_state_logic.cpp`
- **testAciaOddByte()** (8 connections) — `tests/acia_odd_byte_logic.cpp`
- **.dgetpath()** (7 connections) — `tests/gemdos_process_logic.cpp`
- **string** (7 connections)
- **.read16Slow()** (4 connections) — `src/core/Bus.hpp`
- **.wprt()** (4 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **.read()** (3 connections) — `tests/psg_reset_logic.cpp`
- **.str()** (3 connections) — `tests/gemdos_process_logic.cpp`
- **.copy()** (3 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.dtaName()** (3 connections) — `tests/gemdos_process_logic.cpp`
- *... and 32 more nodes in this community*

## Relationships

- [Community 230](Community_230.md) (38 shared connections)
- [Community 415](Community_415.md) (22 shared connections)
- [Community 19](Community_19.md) (22 shared connections)
- [Community 359](Community_359.md) (20 shared connections)
- [Community 14](Community_14.md) (12 shared connections)
- [Community 221](Community_221.md) (7 shared connections)
- [Community 163](Community_163.md) (7 shared connections)
- [Community 369](Community_369.md) (5 shared connections)
- [Community 176](Community_176.md) (4 shared connections)
- [Community 113](Community_113.md) (4 shared connections)
- [Community 550](Community_550.md) (4 shared connections)
- [Community 100](Community_100.md) (4 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/machine_timer_b_aer_logic.cpp`
- `tests/mfp_mmio_decode_logic.cpp`
- `tests/mmio_fidelity_logic.cpp`
- `tests/mmu_logic.cpp`
- `tests/psg_reset_logic.cpp`
- `tests/shifter_state_geometry_logic.cpp`
- `tests/tt_ciin_logic.cpp`

## Audit Trail

- EXTRACTED: 103 (37%)
- INFERRED: 177 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*