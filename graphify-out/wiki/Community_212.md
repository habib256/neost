# Community 212

> 243 nodes

## Key Concepts

- **main()** (239 connections) — `tests/selftest_logic.cpp`
- **.saver()** (128 connections) — `src/core/StateArchive.hpp`
- **.loader()** (127 connections) — `src/core/StateArchive.hpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **.read8()** (43 connections) — `src/io/Scc.hpp`
- **.write8()** (39 connections) — `src/io/Scc.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **.ok()** (32 connections) — `src/core/StateArchive.hpp`
- **.read16()** (27 connections) — `src/core/Bus.hpp`
- **netusbeeSelfTest()** (20 connections) — `src/headless/main_headless.cpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testSccSerial()** (19 connections) — `tests/scc_serial_logic.cpp`
- **.setDateTime()** (18 connections) — `src/io/Rtc.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **testCartridgeKey()** (18 connections) — `tests/selftest_logic.cpp`
- **testSccAutoEcho()** (17 connections) — `tests/scc_auto_echo_logic.cpp`
- **testHostileStates()** (15 connections) — `tests/dsp56001_logic.cpp`
- **testSccRxParity()** (15 connections) — `tests/scc_rx_parity_logic.cpp`
- **testRtcElapsedDifferential()** (14 connections) — `tests/rtc_elapsed_differential_logic.cpp`
- **testSccExtStatus()** (14 connections) — `tests/scc_ext_status_logic.cpp`
- **EchoClockRig** (13 connections) — `tests/scc_echo_tx_clock_logic.cpp`
- **StopRig** (13 connections) — `tests/scc_rx_stop_logic.cpp`
- **.serialize()** (13 connections) — `src/io/Scc.hpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **testRtcBank()** (13 connections) — `tests/rtc_bank_logic.cpp`
- *... and 218 more nodes in this community*

## Relationships

- [Community 248](Community_248.md) (123 shared connections)
- [Community 327](Community_327.md) (98 shared connections)
- [Community 44](Community_44.md) (72 shared connections)
- [Community 359](Community_359.md) (67 shared connections)
- [Community 292](Community_292.md) (39 shared connections)
- [Community 14](Community_14.md) (35 shared connections)
- [Community 10](Community_10.md) (30 shared connections)
- [Community 230](Community_230.md) (29 shared connections)
- [Community 52](Community_52.md) (23 shared connections)
- [Community 163](Community_163.md) (21 shared connections)
- [Community 587](Community_587.md) (18 shared connections)
- [Community 18](Community_18.md) (16 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/core/StateArchive.hpp`
- `src/core/YM2149.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Isp1160.hpp`
- `src/io/Rtc.hpp`
- `src/io/Scc.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/dmasound_state_bounds_logic.cpp`
- `tests/dsp56001_logic.cpp`
- `tests/falcon_ide_logic.cpp`

## Audit Trail

- EXTRACTED: 745 (52%)
- INFERRED: 677 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*