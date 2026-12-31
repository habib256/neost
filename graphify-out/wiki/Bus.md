# Bus

> God node · 352 connections · `src/core/Bus.hpp`

**Community:** [Community 14](Community_14.md)

## Connections by Relation

### contains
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
- *…and 56 more `defines` connection(s) not listed (lowest-degree first to go)*

### method
- .write16() `EXTRACTED`
- .write32() `EXTRACTED`
- .write8() `EXTRACTED`
- .read8() `EXTRACTED`
- .addressMask() `EXTRACTED`
- .read16() `EXTRACTED`
- .peekMapped8() `EXTRACTED`
- .videl() `EXTRACTED`
- .normalizeAddress() `EXTRACTED`
- .read8Slow() `EXTRACTED`
- .mmuTranslate() `EXTRACTED`
- .wide32() `EXTRACTED`
- .busFault() `EXTRACTED`
- .peek8() `EXTRACTED`
- .read32() `EXTRACTED`
- .write8Slow() `EXTRACTED`
- .dmaWrite8() `EXTRACTED`
- .mmioWrite8() `EXTRACTED`
- Bus::peripheralReset() `EXTRACTED`
- .dmaRead8() `EXTRACTED`
- *…and 200 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- MachineType `EXTRACTED`
- main() `EXTRACTED`
- .reset() `INFERRED`
- .serializeState() `INFERRED`
- testTosImageLoad() `INFERRED`
- TtRtc `EXTRACTED`
- .hardReset() `INFERRED`
- .reconfigure() `INFERRED`
- TtScsi `EXTRACTED`
- FalconNvram `EXTRACTED`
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
- *…and 30 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*