# Community 802

> 115 nodes

## Key Concepts

- **YM2149** (114 connections) — `src/core/YM2149.hpp`
- **.synthesizeFrame()** (17 connections) — `src/core/YM2149.hpp`
- **.applyAudioPath()** (12 connections) — `src/core/Machine.hpp`
- **.portsApply()** (12 connections) — `src/core/Machine.hpp`
- **.ym250Hz()** (11 connections) — `src/core/YM2149.hpp`
- **ym_c10_noise_logic.cpp** (11 connections) — `tests/ym_c10_noise_logic.cpp`
- **render()** (10 connections) — `tests/ym_c10_noise_logic.cpp`
- **steStepResponse()** (10 connections) — `tests/ym_c10_noise_logic.cpp`
- **.doSamples250()** (9 connections) — `src/core/YM2149.hpp`
- **.renderHost()** (8 connections) — `src/core/YM2149.hpp`
- **.installGpipHook()** (8 connections) — `src/core/Machine.hpp`
- **.setPortBDac()** (8 connections) — `src/core/YM2149.hpp`
- **Périphériques des ports — un par port : clés joystick / série, DAC Pro Sound, boutons (`--plug`, GUI Dongles)** (8 connections) — `docs/EXTENSIONS.md`
- **.setHpfBypass()** (7 connections) — `src/core/YM2149.hpp`
- **parallelPulse()** (7 connections) — `tests/ym_c10_noise_logic.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.applyRegs()** (6 connections) — `src/core/YM2149.hpp`
- **.synthBlock()** (6 connections) — `src/core/YM2149.hpp`
- **.setGpipReadHook()** (6 connections) — `src/io/Mfp.hpp`
- **.dacRaw()** (6 connections) — `src/core/YM2149.hpp`
- **setReg()** (6 connections) — `tests/ym_c10_noise_logic.cpp`
- **testYmC10Noise()** (6 connections) — `tests/ym_c10_noise_logic.cpp`
- **RegEvent** (5 connections) — `src/core/YM2149.hpp`
- **.ensureMargin()** (5 connections) — `src/core/YM2149.hpp`
- **.updateFromRegs()** (5 connections) — `src/core/YM2149.hpp`
- *... and 90 more nodes in this community*

## Relationships

- [Community 9](Community_9.md) (39 shared connections)
- [Community 757](Community_757.md) (17 shared connections)
- [Community 756](Community_756.md) (10 shared connections)
- [Community 6](Community_6.md) (8 shared connections)
- [Community 290](Community_290.md) (7 shared connections)
- [Community 899](Community_899.md) (5 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 244](Community_244.md) (4 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 3](Community_3.md) (3 shared connections)
- [Community 677](Community_677.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/EXTENSIONS.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/core/YM2149.cpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `src/io/PortDevices.hpp`
- `tests/ym_c10_noise_logic.cpp`

## Audit Trail

- EXTRACTED: 190 (63%)
- INFERRED: 110 (37%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*