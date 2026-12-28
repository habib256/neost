# Bus

> God node · 360 connections · `src/core/Bus.hpp`

**Community:** [Community 14](Community_14.md)

## Connections by Relation

### contains
- Bus.hpp `EXTRACTED`
- Bus.hpp `EXTRACTED`
- MmioSlot `EXTRACTED`
- IoBlock `EXTRACTED`
- MmioRange `EXTRACTED`
- HeatPause `EXTRACTED`
- HeatHostScope `EXTRACTED`

### defines
- FalconMonitor `EXTRACTED`
- MegaSteCache `EXTRACTED`
- watchHook `EXTRACTED`
- dspSync `EXTRACTED`
- dspHostChanged `EXTRACTED`
- mmuCacheConf_ `EXTRACTED`
- mmuCacheRam_ `EXTRACTED`
- mmuCacheMachine_ `EXTRACTED`
- kTtRamBase `EXTRACTED`
- ttScsi `EXTRACTED`
- falconTrace `EXTRACTED`
- gameCart `EXTRACTED`
- shifter `EXTRACTED`
- psg `EXTRACTED`
- glue `EXTRACTED`
- mfpTt `EXTRACTED`
- mfp `EXTRACTED`
- ikbd `EXTRACTED`
- fdc `EXTRACTED`
- dmasnd `EXTRACTED`
- *…and 54 more `defines` connection(s) not listed (lowest-degree first to go)*

### method
- .write16() `EXTRACTED`
- .write32() `EXTRACTED`
- .write8() `EXTRACTED`
- .read8() `EXTRACTED`
- .addressMask() `EXTRACTED`
- .read16() `EXTRACTED`
- .videl() `EXTRACTED`
- .peekMapped8() `EXTRACTED`
- .read8Slow() `EXTRACTED`
- .normalizeAddress() `EXTRACTED`
- .mmuTranslate() `EXTRACTED`
- .wide32() `EXTRACTED`
- .busFault() `EXTRACTED`
- .peek8() `EXTRACTED`
- .read32() `EXTRACTED`
- .write8Slow() `EXTRACTED`
- .dmaWrite8() `EXTRACTED`
- Bus::peripheralReset() `EXTRACTED`
- .dmaRead8() `EXTRACTED`
- .busFaultN() `EXTRACTED`
- *…and 207 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- main() `EXTRACTED`
- MachineType `EXTRACTED`
- .serializeState() `INFERRED`
- .reset() `INFERRED`
- TtRtc `EXTRACTED`
- testTosImageLoad() `INFERRED`
- .hardReset() `INFERRED`
- .reconfigure() `INFERRED`
- FalconNvram `EXTRACTED`
- TtScsi `EXTRACTED`
- drawStatusBar() `INFERRED`
- testMmuMapping() `INFERRED`
- .stateMatchesSession_() `INFERRED`
- FalconTrace `EXTRACTED`
- testFalconScsi() `INFERRED`
- Scu `EXTRACTED`
- FalconCpu `EXTRACTED`
- namedRanges() `INFERRED`
- CartDevice `EXTRACTED`
- machineSummary() `INFERRED`
- *…and 32 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*