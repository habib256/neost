# Bus

> God node · 254 connections · `src/core/Bus.hpp`

**Community:** [Community 14](Community_14.md)

## Connections by Relation

### contains
- Bus.hpp `EXTRACTED`
- MmioSlot `EXTRACTED`

### defines
- MegaSteCache `EXTRACTED`
- watchHook `EXTRACTED`
- ttScsi `EXTRACTED`
- gameCart `EXTRACTED`
- shifter `EXTRACTED`
- psg `EXTRACTED`
- glue `EXTRACTED`
- mfpTt `EXTRACTED`
- mfp `EXTRACTED`
- ikbd `EXTRACTED`
- fdc `EXTRACTED`
- dmasnd `EXTRACTED`
- blitter `EXTRACTED`
- blitterWinStart `EXTRACTED`
- blitterWinEnd `EXTRACTED`
- blitterMasterAccess `EXTRACTED`
- blitterCountCpu `EXTRACTED`
- rtc `EXTRACTED`
- midi `EXTRACTED`
- cpu `EXTRACTED`
- *…and 47 more `defines` connection(s) not listed (lowest-degree first to go)*

### method
- .mmuTranslate() `EXTRACTED`
- .loadTos() `EXTRACTED`
- .busFault() `EXTRACTED`
- .peek8() `EXTRACTED`
- .read8Slow() `EXTRACTED`
- .normalizeAddress() `EXTRACTED`
- .mmioWrite8() `EXTRACTED`
- .hostRamPtr() `EXTRACTED`
- .read16() `EXTRACTED`
- .write16() `EXTRACTED`
- .dmaRead8() `EXTRACTED`
- .romWindowSize() `EXTRACTED`
- .ttRtc() `EXTRACTED`
- .stRamWindowEnd() `EXTRACTED`
- .read8() `EXTRACTED`
- .dmaWrite8() `EXTRACTED`
- .peekMapped8() `EXTRACTED`
- .mmioRead8() `EXTRACTED`
- .write8() `EXTRACTED`
- .steCartWindow() `EXTRACTED`
- *…and 132 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- TtScsi `EXTRACTED`
- Fpu `EXTRACTED`
- MachineType `EXTRACTED`
- TtRtc `EXTRACTED`
- StePads `EXTRACTED`
- testTosImageLoad() `INFERRED`
- .reconfigure() `INFERRED`
- Scu `EXTRACTED`
- FalconNvram `EXTRACTED`
- .hardReset() `INFERRED`
- .reset() `INFERRED`
- CartDevice `EXTRACTED`
- MmuGlue `EXTRACTED`
- .ejectCart() `INFERRED`
- Mfp `EXTRACTED`
- Shifter `EXTRACTED`
- YM2149 `EXTRACTED`
- Ikbd `EXTRACTED`
- Fdc `EXTRACTED`
- DmaSound `EXTRACTED`
- *…and 13 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*