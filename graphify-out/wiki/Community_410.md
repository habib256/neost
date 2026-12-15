# Community 410

> 14 nodes

## Key Concepts

- **testPortDevices()** (25 connections) — `tests/selftest_logic.cpp`
- **.at()** (16 connections) — `src/io/PortDevices.hpp`
- **.portsApply()** (12 connections) — `src/core/Machine.hpp`
- **.setColorMonitor()** (12 connections) — `src/io/Mfp.hpp`
- **Périphériques des ports — un par port : clés joystick / série, DAC Pro Sound, boutons (`--plug`, GUI Dongles)** (8 connections) — `docs/EXTENSIONS.md`
- **.installGpipHook()** (7 connections) — `src/core/Machine.hpp`
- **.setGpipReadHook()** (6 connections) — `src/io/Mfp.hpp`
- **.gpipRead()** (4 connections) — `src/io/PortDevices.hpp`
- **.hasButton()** (4 connections) — `src/io/PortDevices.hpp`
- **.hasSerial()** (4 connections) — `src/io/PortDevices.hpp`
- **.usesPortBDac()** (4 connections) — `src/io/PortDevices.hpp`
- **.buttonPressed()** (3 connections) — `src/io/PortDevices.hpp`
- **Page « Dongles » et adaptateurs de port : `PortDongle` (2026-08-23)** (3 connections) — `CHANGELOG.md`
- **Inventaire des dongles ST connus (recherche 2026-08-23) et pourquoi le reste n'est pas émulé** (1 connections) — `docs/EXTENSIONS.md`

## Relationships

- [Community 51](Community_51.md) (19 shared connections)
- [Community 24](Community_24.md) (7 shared connections)
- [Community 247](Community_247.md) (7 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 296](Community_296.md) (4 shared connections)
- [Community 230](Community_230.md) (3 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 541](Community_541.md) (3 shared connections)
- [Community 212](Community_212.md) (3 shared connections)
- [Community 472](Community_472.md) (2 shared connections)
- [Community 54](Community_54.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `src/core/Machine.hpp`
- `src/io/Mfp.hpp`
- `src/io/PortDevices.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 34 (38%)
- INFERRED: 55 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*