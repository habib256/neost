# Bus

> God node · 331 connections · `src/core/Bus.hpp`

**Community:** [Community 14](Community_14.md)

## Connections by Relation

### contains
- Bus.hpp `EXTRACTED`
- Bus.hpp `EXTRACTED`
- MmioSlot `EXTRACTED`
- IoBlock `EXTRACTED`
- HeatPause `EXTRACTED`
- MmioRange `EXTRACTED`
- HeatHostScope `EXTRACTED`

### defines
- FalconMonitor `EXTRACTED`
- MegaSteCache `EXTRACTED`
- watchHook `EXTRACTED`
- dspSync `EXTRACTED`
- dspHostChanged `EXTRACTED`
- kTtRamBase `EXTRACTED`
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
- *…and 52 more `defines` connection(s) not listed (lowest-degree first to go)*

### method
- .write16() `EXTRACTED`
- .write32() `EXTRACTED`
- .write8() `EXTRACTED`
- .read8() `EXTRACTED`
- .read16() `EXTRACTED`
- .normalizeAddress() `EXTRACTED`
- .mmuTranslate() `EXTRACTED`
- .videl() `EXTRACTED`
- .read8Slow() `EXTRACTED`
- .wide32() `EXTRACTED`
- .busFault() `EXTRACTED`
- .peek8() `EXTRACTED`
- .dmaWrite8() `EXTRACTED`
- .mmioWrite8() `EXTRACTED`
- .ttRtc() `EXTRACTED`
- .read32() `EXTRACTED`
- .dmaRead8() `EXTRACTED`
- .falconNvram() `EXTRACTED`
- Bus::peripheralReset() `EXTRACTED`
- .serialize() `EXTRACTED`
- *…and 184 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- main() `EXTRACTED`
- MachineType `EXTRACTED`
- .serializeState() `INFERRED`
- .reset() `INFERRED`
- testTosImageLoad() `INFERRED`
- TtRtc `EXTRACTED`
- .hardReset() `INFERRED`
- Fpu `EXTRACTED`
- StePads `EXTRACTED`
- .reconfigure() `INFERRED`
- FalconNvram `EXTRACTED`
- TtScsi `EXTRACTED`
- testMmuMapping() `INFERRED`
- .stateMatchesSession_() `INFERRED`
- drawStatusBar() `INFERRED`
- testFalconScsi() `INFERRED`
- Scu `EXTRACTED`
- FalconCpu `EXTRACTED`
- namedRanges() `INFERRED`
- CartDevice `EXTRACTED`
- *…and 28 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*