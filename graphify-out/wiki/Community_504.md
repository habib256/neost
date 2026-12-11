# Community 504

> 111 nodes

## Key Concepts

- **Bus.cpp** (133 connections) — `src/core/Bus.cpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (26 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **.busFault()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.write8()** (19 connections) — `src/core/Shifter.hpp`
- **.peek8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (14 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (14 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (10 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.addressMask()** (10 connections) — `src/core/Bus.hpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **drawBitmapExplorer()** (10 connections) — `src/gui/DebugWindows.cpp`
- *... and 86 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (96 shared connections)
- [Community 230](Community_230.md) (45 shared connections)
- [Community 327](Community_327.md) (25 shared connections)
- [Community 460](Community_460.md) (22 shared connections)
- [Community 27](Community_27.md) (21 shared connections)
- [Community 408](Community_408.md) (12 shared connections)
- [Community 13](Community_13.md) (10 shared connections)
- [Community 5](Community_5.md) (8 shared connections)
- [Community 141](Community_141.md) (7 shared connections)
- [Community 548](Community_548.md) (6 shared connections)
- [Community 264](Community_264.md) (6 shared connections)
- [Community 62](Community_62.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/Shifter.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Fdc.cpp`

## Audit Trail

- EXTRACTED: 307 (48%)
- INFERRED: 337 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*