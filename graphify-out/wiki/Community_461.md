# Community 461

> 21 nodes

## Key Concepts

- **Interruptions (MFP 68901)** (12 connections) — `docs/IMPLEMENTED.md`
- **MfpModemPort** (10 connections) — `src/net/HayesModem.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.hostRxPending()** (5 connections) — `src/io/Mfp.hpp`
- **.reset()** (4 connections) — `src/io/Mfp.hpp`
- **.setStfLowPass()** (4 connections) — `src/core/YM2149.hpp`
- **.serialBaud()** (3 connections) — `src/io/Mfp.hpp`
- **Mfp** (3 connections)
- **.updateIplNow()** (2 connections) — `src/core/Cpu68k.hpp`
- **.iack()** (2 connections) — `src/io/Mfp.hpp`
- **.updateSerialConfig()** (2 connections) — `src/io/Mfp.hpp`
- **.MfpModemPort()** (2 connections) — `src/net/HayesModem.cpp`
- **.toSt()** (2 connections) — `src/net/HayesModem.cpp`
- **.rxRoom()** (2 connections) — `src/net/HayesModem.cpp`
- **.baud()** (2 connections) — `src/net/HayesModem.cpp`
- **.setDcd()** (2 connections) — `src/net/HayesModem.cpp`
- **.setRi()** (2 connections) — `src/net/HayesModem.cpp`
- **.serialUcr()** (2 connections) — `src/io/Mfp.hpp`
- **size_t** (2 connections)
- **lines_** (1 connections) — `src/net/HayesModem.cpp`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 6](Community_6.md) (8 shared connections)
- [Community 37](Community_37.md) (5 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 56](Community_56.md) (2 shared connections)
- [Community 196](Community_196.md) (2 shared connections)
- [Community 28](Community_28.md) (2 shared connections)
- [Community 558](Community_558.md) (2 shared connections)
- [Community 197](Community_197.md) (2 shared connections)
- [Community 400](Community_400.md) (1 shared connections)
- [Community 27](Community_27.md) (1 shared connections)
- [Community 88](Community_88.md) (1 shared connections)
- [Community 284](Community_284.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Cpu68k.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `src/net/HayesModem.cpp`

## Audit Trail

- EXTRACTED: 28 (55%)
- INFERRED: 23 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*