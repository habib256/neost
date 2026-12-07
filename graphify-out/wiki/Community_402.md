# Community 402

> 61 nodes

## Key Concepts

- **.write8()** (44 connections) — `src/core/Bus.hpp`
- **.read8()** (36 connections) — `src/core/Bus.hpp`
- **Shifter::glueSelfTest()** (27 connections) — `src/core/VideoGlue.cpp`
- **machineIsSte()** (27 connections) — `src/core/MachineType.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.read16()** (24 connections) — `src/core/Bus.hpp`
- **netusbeeSelfTest()** (20 connections) — `src/headless/main_headless.cpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **Rig** (16 connections) — `tests/machine_timer_b_aer_logic.cpp`
- **.read32()** (13 connections) — `src/core/Bus.hpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **testTtCback()** (13 connections) — `tests/tt_ciin_logic.cpp`
- **PsgResetRig** (12 connections) — `tests/psg_reset_logic.cpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **testShifterStateGeometry()** (10 connections) — `tests/shifter_state_geometry_logic.cpp`
- **testTtCiin()** (10 connections) — `tests/tt_ciin_logic.cpp`
- **testDmaSoundMmioState()** (9 connections) — `tests/dmasound_mmio_state_logic.cpp`
- **testAciaOddByte()** (8 connections) — `tests/acia_odd_byte_logic.cpp`
- **serialLoopbackSelfTest()** (7 connections) — `src/headless/main_headless.cpp`
- **.setBreakpoint()** (6 connections) — `src/core/Cpu68k.hpp`
- *... and 36 more nodes in this community*

## Relationships

- [Community 230](Community_230.md) (35 shared connections)
- [Community 20](Community_20.md) (23 shared connections)
- [Community 44](Community_44.md) (22 shared connections)
- [Community 176](Community_176.md) (15 shared connections)
- [Community 359](Community_359.md) (15 shared connections)
- [Community 14](Community_14.md) (14 shared connections)
- [Community 438](Community_438.md) (11 shared connections)
- [Community 161](Community_161.md) (8 shared connections)
- [Community 138](Community_138.md) (8 shared connections)
- [Community 163](Community_163.md) (8 shared connections)
- [Community 40](Community_40.md) (7 shared connections)
- [Community 304](Community_304.md) (6 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/MachineType.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/headless/main_headless.cpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/machine_timer_b_aer_logic.cpp`
- `tests/mfp_mmio_decode_logic.cpp`
- `tests/mmio_fidelity_logic.cpp`
- `tests/mmu_logic.cpp`
- `tests/psg_reset_logic.cpp`
- `tests/shifter_state_geometry_logic.cpp`
- `tests/tt_ciin_logic.cpp`

## Audit Trail

- EXTRACTED: 132 (35%)
- INFERRED: 250 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*