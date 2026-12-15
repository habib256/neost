# Community 236

> 22 nodes

## Key Concepts

- **.at()** (16 connections) — `src/io/PortDevices.hpp`
- **.portsApply()** (12 connections) — `src/core/Machine.hpp`
- **.sessionConfig()** (10 connections) — `src/core/Machine.hpp`
- **Port** (8 connections) — `src/io/PortDevices.hpp`
- **.setPortBDac()** (8 connections) — `src/core/YM2149.hpp`
- **Périphériques des ports — un par port : clés joystick / série, DAC Pro Sound, boutons (`--plug`, GUI Dongles)** (8 connections) — `docs/EXTENSIONS.md`
- **.installGpipHook()** (7 connections) — `src/core/Machine.hpp`
- **.setGpipReadHook()** (6 connections) — `src/io/Mfp.hpp`
- **.setRs232Dcd()** (5 connections) — `src/io/Mfp.hpp`
- **.hasButton()** (4 connections) — `src/io/PortDevices.hpp`
- **.hasSerial()** (4 connections) — `src/io/PortDevices.hpp`
- **.usesPortBDac()** (4 connections) — `src/io/PortDevices.hpp`
- **.fastFdc()** (3 connections) — `src/io/Fdc.hpp`
- **.buttonPressed()** (3 connections) — `src/io/PortDevices.hpp`
- **Page « Dongles » et adaptateurs de port : `PortDongle` (2026-08-23)** (3 connections) — `CHANGELOG.md`
- **CartButton** (1 connections) — `src/io/PortDevices.hpp`
- **Count** (1 connections) — `src/io/PortDevices.hpp`
- **Joy0** (1 connections) — `src/io/PortDevices.hpp`
- **Joy1** (1 connections) — `src/io/PortDevices.hpp`
- **Printer** (1 connections) — `src/io/PortDevices.hpp`
- **Rs232** (1 connections) — `src/io/PortDevices.hpp`
- **Inventaire des dongles ST connus (recherche 2026-08-23) et pourquoi le reste n'est pas émulé** (1 connections) — `docs/EXTENSIONS.md`

## Relationships

- [Community 51](Community_51.md) (18 shared connections)
- [Community 541](Community_541.md) (8 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 292](Community_292.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 383](Community_383.md) (2 shared connections)
- [Community 674](Community_674.md) (2 shared connections)
- [Community 574](Community_574.md) (2 shared connections)
- [Community 183](Community_183.md) (1 shared connections)
- [Community 59](Community_59.md) (1 shared connections)
- [Community 12](Community_12.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/PortDevices.hpp`

## Audit Trail

- EXTRACTED: 35 (43%)
- INFERRED: 47 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*