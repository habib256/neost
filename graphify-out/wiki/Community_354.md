# Community 354

> 29 nodes

## Key Concepts

- **.addBusWaitCycles()** (15 connections) — `src/core/Cpu68k.hpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **serialLoopbackSelfTest()** (7 connections) — `src/headless/main_headless.cpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.addPsgWaitCycles()** (5 connections) — `src/core/Cpu68k.hpp`
- **Fdc::registerWait()** (5 connections) — `src/io/Fdc.cpp`
- **testFdcForceInterrupt()** (5 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **9. 🔁 Validation du port et questions du 68000** (5 connections) — `TODO.md`
- **.onSlice()** (4 connections) — `src/core/Blitter.hpp`
- **.start()** (4 connections) — `src/core/Blitter.hpp`
- **.rdPsg()** (4 connections) — `src/core/Bus.hpp`
- **Cpu68k::addAciaWaitCycles()** (4 connections) — `src/core/Cpu68k.cpp`
- **.read8()** (4 connections) — `src/core/YM2149.hpp`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (4 connections) — `docs/FX68K_BENCH.md`
- **Questions du 68000** (4 connections) — `TODO.md`
- **.coreChecksum()** (3 connections) — `src/core/Cpu68k.hpp`
- **Cpu68k::addMfpWaitCycles()** (3 connections) — `src/core/Cpu68k.cpp`
- **Le blitter a enfin un étalon — et il trouve une divergence (A1+A2+A3) (2026-08-26)** (3 connections) — `CHANGELOG.md`
- **.finishTransfer()** (2 connections) — `src/core/Blitter.hpp`
- **.lineLenEnv()** (2 connections) — `src/core/Shifter.hpp`
- **main()** (2 connections) — `tests/fdc_force_interrupt_logic.cpp`
- *... and 4 more nodes in this community*

## Relationships

- [Community 71](Community_71.md) (13 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 183](Community_183.md) (4 shared connections)
- [Community 12](Community_12.md) (4 shared connections)
- [Community 187](Community_187.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 125](Community_125.md) (3 shared connections)
- [Community 499](Community_499.md) (3 shared connections)
- [Community 28](Community_28.md) (3 shared connections)
- [Community 127](Community_127.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 9](Community_9.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Shifter.hpp`
- `src/core/YM2149.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/fdc_force_interrupt_logic.cpp`

## Audit Trail

- EXTRACTED: 46 (39%)
- INFERRED: 71 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*