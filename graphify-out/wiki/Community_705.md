# Community 705

> 30 nodes

## Key Concepts

- **testPortDevices()** (25 connections) — `tests/selftest_logic.cpp`
- **.portsApply()** (12 connections) — `src/core/Machine.hpp`
- **MfpModemPort** (10 connections) — `src/net/HayesModem.cpp`
- **testMfpGpipComposite()** (10 connections) — `tests/mfp_gpip_composite_logic.cpp`
- **.pressButton()** (8 connections) — `src/io/PortDevices.hpp`
- **.installGpipHook()** (8 connections) — `src/core/Machine.hpp`
- **.setPortBDac()** (8 connections) — `src/core/YM2149.hpp`
- **Périphériques des ports — un par port : clés joystick / série, DAC Pro Sound, boutons (`--plug`, GUI Dongles)** (8 connections) — `docs/EXTENSIONS.md`
- **.onVbl()** (7 connections) — `src/io/PortDevices.hpp`
- **.setGpipReadHook()** (6 connections) — `src/io/Mfp.hpp`
- **.setMonitorButton()** (6 connections) — `src/io/Mfp.hpp`
- **.setRs232Ri()** (6 connections) — `src/io/Mfp.hpp`
- **.onPortA()** (5 connections) — `src/io/PortDevices.hpp`
- **.setRs232Dcd()** (5 connections) — `src/io/Mfp.hpp`
- **.gpipRead()** (4 connections) — `src/io/PortDevices.hpp`
- **.hasSerial()** (4 connections) — `src/io/PortDevices.hpp`
- **mfp_gpip_composite_logic.cpp** (4 connections) — `tests/mfp_gpip_composite_logic.cpp`
- **.serialBaud()** (3 connections) — `src/io/Mfp.hpp`
- **.buttonPressed()** (3 connections) — `src/io/PortDevices.hpp`
- **Mfp** (3 connections)
- **Mfp** (3 connections)
- **Page « Dongles » et adaptateurs de port : `PortDongle` (2026-08-23)** (3 connections) — `CHANGELOG.md`
- **.MfpModemPort()** (2 connections) — `src/net/HayesModem.cpp`
- **.toSt()** (2 connections) — `src/net/HayesModem.cpp`
- **.baud()** (2 connections) — `src/net/HayesModem.cpp`
- *... and 5 more nodes in this community*

## Relationships

- [Community 290](Community_290.md) (27 shared connections)
- [Community 6](Community_6.md) (14 shared connections)
- [Community 593](Community_593.md) (8 shared connections)
- [Community 85](Community_85.md) (6 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 802](Community_802.md) (3 shared connections)
- [Community 170](Community_170.md) (2 shared connections)
- [Community 899](Community_899.md) (2 shared connections)
- [Community 56](Community_56.md) (1 shared connections)
- [Community 70](Community_70.md) (1 shared connections)
- [Community 541](Community_541.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `src/io/PortDevices.hpp`
- `src/net/HayesModem.cpp`
- `tests/mfp_gpip_composite_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 61 (50%)
- INFERRED: 60 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*