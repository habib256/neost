# Community 20

> 242 nodes

## Key Concepts

- **.saver()** (128 connections) — `src/core/StateArchive.hpp`
- **.loader()** (127 connections) — `src/core/StateArchive.hpp`
- **.read8()** (43 connections) — `src/io/Scc.hpp`
- **.write8()** (39 connections) — `src/io/Scc.hpp`
- **testSccSerial()** (19 connections) — `tests/scc_serial_logic.cpp`
- **testSccAutoEcho()** (17 connections) — `tests/scc_auto_echo_logic.cpp`
- **testSccRxParity()** (15 connections) — `tests/scc_rx_parity_logic.cpp`
- **testSccExtStatus()** (14 connections) — `tests/scc_ext_status_logic.cpp`
- **StopRig** (13 connections) — `tests/scc_rx_stop_logic.cpp`
- **.serialize()** (13 connections) — `src/io/Scc.hpp`
- **ErrorIrqRig** (12 connections) — `tests/scc_rx_error_irq_logic.cpp`
- **BrgEchoRig** (12 connections) — `tests/scc_echo_brg_config_logic.cpp`
- **BrgControlRig** (12 connections) — `tests/scc_echo_brg_control_logic.cpp`
- **testSccRxErrorIrq()** (12 connections) — `tests/scc_rx_error_irq_logic.cpp`
- **Rig** (11 connections) — `tests/scc_serial_logic.cpp`
- **ErrorModeRig** (11 connections) — `tests/scc_rx_error_mode_logic.cpp`
- **ResetRig** (11 connections) — `tests/scc_channel_reset_logic.cpp`
- **Rig** (11 connections) — `tests/selftest_scc.cpp`
- **testSccRxErrorMode()** (11 connections) — `tests/scc_rx_error_mode_logic.cpp`
- **testSccBreakStatus()** (10 connections) — `tests/scc_break_status_logic.cpp`
- **testSccEomReset()** (10 connections) — `tests/scc_eom_reset_logic.cpp`
- **PriorityRig** (9 connections) — `tests/scc_ack_priority_logic.cpp`
- **testSccRxStop()** (9 connections) — `tests/scc_rx_stop_logic.cpp`
- **testStxSectorDam()** (9 connections) — `tests/stx_sector_dam_logic.cpp`
- **Bus::runTtSccDma()** (8 connections) — `src/core/Bus.cpp`
- *... and 217 more nodes in this community*

## Relationships

- [Community 475](Community_475.md) (121 shared connections)
- [Community 46](Community_46.md) (71 shared connections)
- [Community 37](Community_37.md) (58 shared connections)
- [Community 85](Community_85.md) (24 shared connections)
- [Community 243](Community_243.md) (15 shared connections)
- [Community 9](Community_9.md) (12 shared connections)
- [Community 292](Community_292.md) (11 shared connections)
- [Community 163](Community_163.md) (10 shared connections)
- [Community 65](Community_65.md) (9 shared connections)
- [Community 87](Community_87.md) (8 shared connections)
- [Community 155](Community_155.md) (6 shared connections)
- [Community 255](Community_255.md) (5 shared connections)

## Source Files

- `docs/TT_BRINGUP.md`
- `src/core/Bus.cpp`
- `src/core/StateArchive.hpp`
- `src/io/Scc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_state_bounds_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_snapshot_logic.cpp`
- `tests/ikbd_acia_format_logic.cpp`
- `tests/ikbd_acia_init_logic.cpp`
- `tests/ikbd_acia_reset_logic.cpp`
- `tests/ikbd_autosend_logic.cpp`
- `tests/ikbd_monitor_logic.cpp`
- `tests/ikbd_mouse_monitor_logic.cpp`

## Audit Trail

- EXTRACTED: 631 (76%)
- INFERRED: 203 (24%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*