# Community 531

> 45 nodes

## Key Concepts

- **testPortDevices()** (25 connections) — `tests/selftest_logic.cpp`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- **.portsApply()** (12 connections) — `src/core/Machine.hpp`
- **.setSecondCycles()** (12 connections) — `src/io/Rtc.hpp`
- **MfpModemPort** (10 connections) — `src/net/HayesModem.cpp`
- **testMfpGpipComposite()** (10 connections) — `tests/mfp_gpip_composite_logic.cpp`
- **Les extensions, une par une** (10 connections) — `docs/EXTENSIONS.md`
- **.syncDsp()** (8 connections) — `src/core/Machine.hpp`
- **.pressButton()** (8 connections) — `src/io/PortDevices.hpp`
- **Machine::beginFrame_()** (8 connections) — `src/core/Machine.cpp`
- **.setPortBDac()** (8 connections) — `src/core/YM2149.hpp`
- **Périphériques des ports — un par port : clés joystick / série, DAC Pro Sound, boutons (`--plug`, GUI Dongles)** (8 connections) — `docs/EXTENSIONS.md`
- **.onVbl()** (7 connections) — `src/io/PortDevices.hpp`
- **.installGpipHook()** (7 connections) — `src/core/Machine.hpp`
- **.setGpipReadHook()** (6 connections) — `src/io/Mfp.hpp`
- **.setMonitorButton()** (6 connections) — `src/io/Mfp.hpp`
- **.setRs232Ri()** (6 connections) — `src/io/Mfp.hpp`
- **.onPortA()** (5 connections) — `src/io/PortDevices.hpp`
- **.hostRxPending()** (5 connections) — `src/io/Mfp.hpp`
- **.setRs232Dcd()** (5 connections) — `src/io/Mfp.hpp`
- **.gpipRead()** (4 connections) — `src/io/PortDevices.hpp`
- **.hasSerial()** (4 connections) — `src/io/PortDevices.hpp`
- **mfp_gpip_composite_logic.cpp** (4 connections) — `tests/mfp_gpip_composite_logic.cpp`
- **.rtcSecondCycles_()** (3 connections) — `src/core/Machine.hpp`
- **.serialBaud()** (3 connections) — `src/io/Mfp.hpp`
- *... and 20 more nodes in this community*

## Relationships

- [Community 820](Community_820.md) (25 shared connections)
- [Community 6](Community_6.md) (15 shared connections)
- [Community 592](Community_592.md) (12 shared connections)
- [Community 36](Community_36.md) (11 shared connections)
- [Community 10](Community_10.md) (10 shared connections)
- [Community 200](Community_200.md) (5 shared connections)
- [Community 7](Community_7.md) (4 shared connections)
- [Community 419](Community_419.md) (3 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 54](Community_54.md) (2 shared connections)
- [Community 464](Community_464.md) (2 shared connections)
- [Community 5](Community_5.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `src/core/FalconTrace.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `src/io/PortDevices.hpp`
- `src/io/Rtc.hpp`
- `src/net/HayesModem.cpp`
- `tests/mfp_gpip_composite_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 88 (50%)
- INFERRED: 89 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*