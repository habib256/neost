# Community 243

> 16 nodes

## Key Concepts

- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- **Périphériques des ports — un par port : clés joystick / série, DAC Pro Sound, boutons (`--plug`, GUI Dongles)** (8 connections) — `docs/EXTENSIONS.md`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- **.setPortBDac()** (7 connections) — `src/core/YM2149.hpp`
- **.writeRegisters()** (6 connections) — `src/core/Blitter.hpp`
- **.setScheduler()** (6 connections) — `src/core/Cpu68k.hpp`
- **.program()** (6 connections) — `tests/selftest_logic.cpp`
- **.configureCopy()** (6 connections) — `tests/blitter_rmw_logic.cpp`
- **.setGpipReadHook()** (6 connections) — `src/io/Mfp.hpp`
- **regWriteMask()** (6 connections) — `src/core/Blitter.cpp`
- **Page « Dongles » et adaptateurs de port : `PortDongle` (2026-08-23)** (3 connections) — `CHANGELOG.md`
- **Inventaire des dongles ST connus (recherche 2026-08-23) et pourquoi le reste n'est pas émulé** (1 connections) — `docs/EXTENSIONS.md`

## Relationships

- [Community 71](Community_71.md) (12 shared connections)
- [Community 245](Community_245.md) (6 shared connections)
- [Community 230](Community_230.md) (6 shared connections)
- [Community 467](Community_467.md) (5 shared connections)
- [Community 58](Community_58.md) (5 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 87](Community_87.md) (4 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 102](Community_102.md) (3 shared connections)
- [Community 621](Community_621.md) (2 shared connections)
- [Community 28](Community_28.md) (2 shared connections)
- [Community 504](Community_504.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 29 (34%)
- INFERRED: 56 (66%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*