# Community 61

> 80 nodes

## Key Concepts

- **.hardReset()** (57 connections) — `src/core/Machine.hpp`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **.setDateTime()** (18 connections) — `src/io/Rtc.hpp`
- **testRtcElapsedDifferential()** (14 connections) — `tests/rtc_elapsed_differential_logic.cpp`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- **testRtcBank()** (13 connections) — `tests/rtc_bank_logic.cpp`
- **testRtcWriteOnly()** (13 connections) — `tests/rtc_write_only_logic.cpp`
- **.setSecondCycles()** (12 connections) — `src/io/Rtc.hpp`
- **.write8()** (11 connections) — `src/io/Rtc.hpp`
- **testRtcLongElapsed()** (11 connections) — `tests/rtc_long_elapsed_logic.cpp`
- **testRtcTimer()** (11 connections) — `tests/rtc_timer_logic.cpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (11 connections) — `docs/IMPLEMENTED.md`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **.serialize()** (10 connections) — `src/io/Rtc.hpp`
- **.setClock()** (10 connections) — `src/io/Rtc.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdMfp()** (7 connections) — `src/core/Bus.hpp`
- **.applyHpfStereo()** (7 connections) — `src/core/DmaSound.hpp`
- **.syncDsp()** (7 connections) — `src/core/Machine.hpp`
- **.read8()** (7 connections) — `src/io/Rtc.hpp`
- **Machine::beginFrame_()** (7 connections) — `src/core/Machine.cpp`
- **configure()** (7 connections) — `tests/rtc_elapsed_differential_logic.cpp`
- *... and 55 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (24 shared connections)
- [Community 653](Community_653.md) (23 shared connections)
- [Community 113](Community_113.md) (21 shared connections)
- [Community 553](Community_553.md) (14 shared connections)
- [Community 627](Community_627.md) (13 shared connections)
- [Community 6](Community_6.md) (13 shared connections)
- [Community 14](Community_14.md) (9 shared connections)
- [Community 165](Community_165.md) (7 shared connections)
- [Community 8](Community_8.md) (7 shared connections)
- [Community 27](Community_27.md) (6 shared connections)
- [Community 37](Community_37.md) (6 shared connections)
- [Community 296](Community_296.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/io/Rtc.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/rtc_bank_logic.cpp`
- `tests/rtc_elapsed_differential_logic.cpp`
- `tests/rtc_long_elapsed_logic.cpp`
- `tests/rtc_long_phase_logic.cpp`
- `tests/rtc_timer_logic.cpp`
- `tests/rtc_write_only_logic.cpp`

## Audit Trail

- EXTRACTED: 149 (42%)
- INFERRED: 208 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*