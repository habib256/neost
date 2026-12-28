# Community 705

> 49 nodes

## Key Concepts

- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Interruptions (MFP 68901)** (12 connections) — `docs/IMPLEMENTED.md`
- **MfpModemPort** (10 connections) — `src/net/HayesModem.cpp`
- **render()** (10 connections) — `tests/ym_c10_noise_logic.cpp`
- **ym_c10_noise_logic.cpp** (9 connections) — `tests/ym_c10_noise_logic.cpp`
- **parallelPulse()** (7 connections) — `tests/ym_c10_noise_logic.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.hostRxPending()** (5 connections) — `src/io/Mfp.hpp`
- **.setStfLowPass()** (5 connections) — `src/core/YM2149.hpp`
- **setReg()** (5 connections) — `tests/ym_c10_noise_logic.cpp`
- **testYmC10Noise()** (5 connections) — `tests/ym_c10_noise_logic.cpp`
- **10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **14. TOS et configuration — `Machine.cpp` ↔ `tos.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.reset()** (4 connections) — `src/io/Mfp.hpp`
- **.serialBaud()** (3 connections) — `src/io/Mfp.hpp`
- **swing()** (3 connections) — `tests/ym_c10_noise_logic.cpp`
- **vector** (3 connections)
- **Mfp** (3 connections)
- **Refermés** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateIplNow()** (2 connections) — `src/core/Cpu68k.hpp`
- **.MfpModemPort()** (2 connections) — `src/net/HayesModem.cpp`
- **.toSt()** (2 connections) — `src/net/HayesModem.cpp`
- **.rxRoom()** (2 connections) — `src/net/HayesModem.cpp`
- *... and 24 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (10 shared connections)
- [Community 593](Community_593.md) (6 shared connections)
- [Community 151](Community_151.md) (6 shared connections)
- [Community 899](Community_899.md) (4 shared connections)
- [Community 7](Community_7.md) (4 shared connections)
- [Community 170](Community_170.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 802](Community_802.md) (2 shared connections)
- [Community 49](Community_49.md) (2 shared connections)
- [Community 150](Community_150.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 557](Community_557.md) (2 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Cpu68k.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `src/net/HayesModem.cpp`
- `tests/ym_c10_noise_logic.cpp`

## Audit Trail

- EXTRACTED: 81 (70%)
- INFERRED: 35 (30%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*