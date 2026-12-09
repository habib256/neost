# Community 275

> 23 nodes

## Key Concepts

- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Audit Hatari, 7ᵉ à 9ᵉ passes : chasses après le gain de performance (2026-08-06)** (12 connections) — `CHANGELOG.md`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.resbReset()** (5 connections) — `src/core/DmaSound.hpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.fifoRefill()** (4 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (4 connections) — `src/core/DmaSound.hpp`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.lmcYmFactor()** (3 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (3 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (3 connections) — `src/core/DmaSound.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **.setOutputScale()** (3 connections) — `src/core/YM2149.hpp`
- **2026-12-05 — DSP56001 : erreurs du SSI d'après le manuel, rustine d'Hatari retirée** (3 connections) — `CHANGELOG.md`
- **Le fetch du son DMA se mesure enfin — et c'est l'oracle qui ne se reproduit pas (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 10](Community_10.md) (6 shared connections)
- [Community 13](Community_13.md) (6 shared connections)
- [Community 12](Community_12.md) (6 shared connections)
- [Community 23](Community_23.md) (5 shared connections)
- [Community 28](Community_28.md) (4 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 18](Community_18.md) (2 shared connections)
- [Community 230](Community_230.md) (2 shared connections)
- [Community 116](Community_116.md) (2 shared connections)
- [Community 162](Community_162.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 371](Community_371.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 36 (37%)
- INFERRED: 61 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*