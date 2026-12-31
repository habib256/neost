# Community 802

> 111 nodes

## Key Concepts

- **YM2149** (114 connections) — `src/core/YM2149.hpp`
- **.synthesizeFrame()** (17 connections) — `src/core/YM2149.hpp`
- **.applyAudioPath()** (12 connections) — `src/core/Machine.hpp`
- **.ym250Hz()** (11 connections) — `src/core/YM2149.hpp`
- **ym_c10_noise_logic.cpp** (11 connections) — `tests/ym_c10_noise_logic.cpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **render()** (10 connections) — `tests/ym_c10_noise_logic.cpp`
- **steStepResponse()** (10 connections) — `tests/ym_c10_noise_logic.cpp`
- **.doSamples250()** (9 connections) — `src/core/YM2149.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addPsgWaitCycles()** (8 connections) — `src/core/Cpu68k.hpp`
- **.renderHost()** (8 connections) — `src/core/YM2149.hpp`
- **.setHpfBypass()** (7 connections) — `src/core/YM2149.hpp`
- **parallelPulse()** (7 connections) — `tests/ym_c10_noise_logic.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **5. PSG / YM2149 (psg.c, sound.c)** (7 connections) — `docs/HATARI_MAPPING.md`
- **.applyRegs()** (6 connections) — `src/core/YM2149.hpp`
- **.synthBlock()** (6 connections) — `src/core/YM2149.hpp`
- **.dacRaw()** (6 connections) — `src/core/YM2149.hpp`
- **setReg()** (6 connections) — `tests/ym_c10_noise_logic.cpp`
- **testYmC10Noise()** (6 connections) — `tests/ym_c10_noise_logic.cpp`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **.ensureMargin()** (5 connections) — `src/core/YM2149.hpp`
- **.updateFromRegs()** (5 connections) — `src/core/YM2149.hpp`
- **.setRs232LineSink()** (5 connections) — `src/core/Machine.hpp`
- *... and 86 more nodes in this community*

## Relationships

- [Community 9](Community_9.md) (37 shared connections)
- [Community 757](Community_757.md) (18 shared connections)
- [Community 505](Community_505.md) (12 shared connections)
- [Community 14](Community_14.md) (7 shared connections)
- [Community 13](Community_13.md) (7 shared connections)
- [Community 292](Community_292.md) (6 shared connections)
- [Community 899](Community_899.md) (4 shared connections)
- [Community 683](Community_683.md) (3 shared connections)
- [Community 752](Community_752.md) (3 shared connections)
- [Community 61](Community_61.md) (3 shared connections)
- [Community 3](Community_3.md) (3 shared connections)
- [Community 533](Community_533.md) (2 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/YM2149.cpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/ym_c10_noise_logic.cpp`

## Audit Trail

- EXTRACTED: 186 (63%)
- INFERRED: 108 (37%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*