# Community 590

> 37 nodes

## Key Concepts

- **testPortDevices()** (25 connections) — `tests/selftest_logic.cpp`
- **.at()** (16 connections) — `src/io/PortDevices.hpp`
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
- **.setParallelJoysticks()** (4 connections) — `src/core/Machine.hpp`
- **.setHasDmaSound()** (4 connections) — `src/io/Mfp.hpp`
- **.hasButton()** (4 connections) — `src/io/PortDevices.hpp`
- **.hasSerial()** (4 connections) — `src/io/PortDevices.hpp`
- **.usesPortBDac()** (4 connections) — `src/io/PortDevices.hpp`
- **mfp_gpip_composite_logic.cpp** (4 connections) — `tests/mfp_gpip_composite_logic.cpp`
- **.buttonPressed()** (3 connections) — `src/io/PortDevices.hpp`
- **Mfp** (3 connections)
- *... and 12 more nodes in this community*

## Relationships

- [Community 196](Community_196.md) (24 shared connections)
- [Community 6](Community_6.md) (16 shared connections)
- [Community 214](Community_214.md) (9 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 87](Community_87.md) (9 shared connections)
- [Community 244](Community_244.md) (3 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 234](Community_234.md) (3 shared connections)
- [Community 466](Community_466.md) (2 shared connections)
- [Community 475](Community_475.md) (2 shared connections)
- [Community 405](Community_405.md) (1 shared connections)
- [Community 206](Community_206.md) (1 shared connections)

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

- EXTRACTED: 73 (50%)
- INFERRED: 72 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*