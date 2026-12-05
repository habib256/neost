# Community 416

> 18 nodes

## Key Concepts

- **.portsApply()** (12 connections) — `src/core/Machine.hpp`
- **Les extensions, une par une** (10 connections) — `docs/EXTENSIONS.md`
- **Périphériques des ports — un par port : clés joystick / série, DAC Pro Sound, boutons (`--plug`, GUI Dongles)** (8 connections) — `docs/EXTENSIONS.md`
- **.installGpipHook()** (7 connections) — `src/core/Machine.hpp`
- **.setPortBDac()** (7 connections) — `src/core/YM2149.hpp`
- **.setGpipReadHook()** (6 connections) — `src/io/Mfp.hpp`
- **.gpipRead()** (4 connections) — `src/io/PortDevices.hpp`
- **.buttonPressed()** (3 connections) — `src/io/PortDevices.hpp`
- **Page « Dongles » et adaptateurs de port : `PortDongle` (2026-08-23)** (3 connections) — `CHANGELOG.md`
- **Clé Steinberg — dongle Cubase sur le port cartouche (`--dongle`, GUI Dongles)** (3 connections) — `docs/EXTENSIONS.md`
- **EtherNEC — NE2000 sur le port cartouche (`--ethernec`, GUI Network)** (2 connections) — `docs/EXTENSIONS.md`
- **Modem Hayes sur RS-232 (`--modem`, GUI Network)** (2 connections) — `docs/EXTENSIONS.md`
- **Recette de capture matérielle (à faire quand une clé et un logiciel sont réunis)** (2 connections) — `docs/EXTENSIONS.md`
- **UltraSatan — interface SD/MMC sur le bus ACSI (`--ultrasatan`, GUI Hard disks)** (2 connections) — `docs/EXTENSIONS.md`
- **Inventaire des dongles ST connus (recherche 2026-08-23) et pourquoi le reste n'est pas émulé** (1 connections) — `docs/EXTENSIONS.md`
- **NetUSBee — NE2000 + hôte USB ISP1160 sur le port cartouche (`--netusbee`, GUI Network)** (1 connections) — `docs/EXTENSIONS.md`
- **Oracle : trace de référence et rejeu (`--key-log`, `--key-replay`)** (1 connections) — `docs/EXTENSIONS.md`
- **Tests UltraSatan + NetUSBee** (1 connections) — `docs/EXTENSIONS.md`

## Relationships

- [Community 51](Community_51.md) (8 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 41](Community_41.md) (4 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 52](Community_52.md) (1 shared connections)
- [Community 228](Community_228.md) (1 shared connections)
- [Community 37](Community_37.md) (1 shared connections)
- [Community 140](Community_140.md) (1 shared connections)
- [Community 28](Community_28.md) (1 shared connections)
- [Community 130](Community_130.md) (1 shared connections)
- [Community 23](Community_23.md) (1 shared connections)
- [Community 232](Community_232.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `src/io/PortDevices.hpp`

## Audit Trail

- EXTRACTED: 26 (47%)
- INFERRED: 29 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*