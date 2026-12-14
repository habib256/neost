# Community 76

> 33 nodes

## Key Concepts

- **testPortDevices()** (25 connections) — `tests/selftest_logic.cpp`
- **.portsApply()** (12 connections) — `src/core/Machine.hpp`
- **MfpModemPort** (10 connections) — `src/net/HayesModem.cpp`
- **testMfpGpipComposite()** (10 connections) — `tests/mfp_gpip_composite_logic.cpp`
- **.pressButton()** (8 connections) — `src/io/PortDevices.hpp`
- **Périphériques des ports — un par port : clés joystick / série, DAC Pro Sound, boutons (`--plug`, GUI Dongles)** (8 connections) — `docs/EXTENSIONS.md`
- **.onVbl()** (7 connections) — `src/io/PortDevices.hpp`
- **.installGpipHook()** (7 connections) — `src/core/Machine.hpp`
- **.setGpipReadHook()** (6 connections) — `src/io/Mfp.hpp`
- **.setMonitorButton()** (6 connections) — `src/io/Mfp.hpp`
- **.setRs232Ri()** (6 connections) — `src/io/Mfp.hpp`
- **.setMfp()** (5 connections) — `src/core/DmaSound.hpp`
- **.onPortA()** (5 connections) — `src/io/PortDevices.hpp`
- **.hostRxPending()** (5 connections) — `src/io/Mfp.hpp`
- **.setRs232Dcd()** (5 connections) — `src/io/Mfp.hpp`
- **.gpipRead()** (4 connections) — `src/io/PortDevices.hpp`
- **.setHasDmaSound()** (4 connections) — `src/io/Mfp.hpp`
- **.hasSerial()** (4 connections) — `src/io/PortDevices.hpp`
- **mfp_gpip_composite_logic.cpp** (4 connections) — `tests/mfp_gpip_composite_logic.cpp`
- **.buttonPressed()** (3 connections) — `src/io/PortDevices.hpp`
- **Mfp** (3 connections)
- **Mfp** (3 connections)
- **Page « Dongles » et adaptateurs de port : `PortDongle` (2026-08-23)** (3 connections) — `CHANGELOG.md`
- **.MfpModemPort()** (2 connections) — `src/net/HayesModem.cpp`
- **.toSt()** (2 connections) — `src/net/HayesModem.cpp`
- *... and 8 more nodes in this community*

## Relationships

- [Community 51](Community_51.md) (20 shared connections)
- [Community 6](Community_6.md) (15 shared connections)
- [Community 451](Community_451.md) (10 shared connections)
- [Community 24](Community_24.md) (8 shared connections)
- [Community 49](Community_49.md) (6 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 118](Community_118.md) (2 shared connections)
- [Community 405](Community_405.md) (2 shared connections)
- [Community 142](Community_142.md) (1 shared connections)
- [Community 472](Community_472.md) (1 shared connections)
- [Community 120](Community_120.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/io/Mfp.hpp`
- `src/io/PortDevices.hpp`
- `src/net/HayesModem.cpp`
- `tests/mfp_gpip_composite_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 65 (52%)
- INFERRED: 60 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*