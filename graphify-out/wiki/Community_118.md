# Community 118

> 49 nodes

## Key Concepts

- **.reset()** (56 connections) — `src/core/Machine.hpp`
- **.hardReset()** (55 connections) — `src/core/Machine.hpp`
- **.run()** (33 connections) — `src/core/Cpu68k.hpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (23 connections) — `CHANGELOG.md`
- **.loadStateBody_()** (21 connections) — `src/core/Machine.hpp`
- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **.ttRtc()** (15 connections) — `src/core/Bus.hpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **.setTtRamSize()** (13 connections) — `src/core/Machine.hpp`
- **testTtCback()** (13 connections) — `tests/tt_ciin_logic.cpp`
- **.falconNvram()** (12 connections) — `src/core/Bus.hpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (11 connections) — `docs/IMPLEMENTED.md`
- **CartDevice** (10 connections) — `src/core/CartDevice.hpp`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **.abortParked_()** (10 connections) — `src/core/Machine.hpp`
- **loadRtcFromConfig()** (9 connections) — `src/gui/App.cpp`
- **snapshotRtc()** (9 connections) — `src/gui/App.cpp`
- **.setPrinterFile()** (8 connections) — `src/core/Machine.hpp`
- **.step()** (6 connections) — `tests/blitter_rmw_logic.cpp`
- **.addCartDevice()** (6 connections) — `src/core/Bus.hpp`
- **.refreshUds()** (6 connections) — `src/core/Bus.hpp`
- **.removeCartDevice()** (6 connections) — `src/core/Bus.hpp`
- **testPsgOddWrite()** (6 connections) — `tests/psg_odd_write_logic.cpp`
- **Disque dur GEMDOS (émulation HD façon Hatari)** (6 connections) — `docs/IMPLEMENTED.md`
- *... and 24 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (29 shared connections)
- [Community 230](Community_230.md) (24 shared connections)
- [Community 447](Community_447.md) (21 shared connections)
- [Community 18](Community_18.md) (19 shared connections)
- [Community 14](Community_14.md) (17 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 6](Community_6.md) (12 shared connections)
- [Community 37](Community_37.md) (10 shared connections)
- [Community 13](Community_13.md) (10 shared connections)
- [Community 40](Community_40.md) (9 shared connections)
- [Community 136](Community_136.md) (7 shared connections)
- [Community 467](Community_467.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/CartDevice.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/core/StateArchive.hpp`
- `src/gui/App.cpp`
- `src/io/GemdosHd.cpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/psg_odd_write_logic.cpp`
- `tests/tt_ciin_logic.cpp`

## Audit Trail

- EXTRACTED: 109 (27%)
- INFERRED: 289 (73%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*