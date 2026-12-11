# Bus

> God node · 330 connections · `src/core/Bus.hpp`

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
- .mmuTranslate() `EXTRACTED`
- .normalizeAddress() `EXTRACTED`
- .videl() `EXTRACTED`
- .read16() `EXTRACTED`
- .read8Slow() `EXTRACTED`
- .wide32() `EXTRACTED`
- .busFault() `EXTRACTED`
- .peek8() `EXTRACTED`
- .mmioWrite8() `EXTRACTED`
- .ttRtc() `EXTRACTED`
- .dmaWrite8() `EXTRACTED`
- .falconNvram() `EXTRACTED`
- Bus::peripheralReset() `EXTRACTED`
- .serialize() `EXTRACTED`
- .loadTosImage() `EXTRACTED`
- .dmaRead8() `EXTRACTED`
- *…and 184 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- main() `EXTRACTED`
- MachineType `EXTRACTED`
- .serializeState() `INFERRED`
- TtRtc `EXTRACTED`
- Fpu `EXTRACTED`
- StePads `EXTRACTED`
- .hardReset() `INFERRED`
- .reconfigure() `INFERRED`
- .reset() `INFERRED`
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
- machineSummary() `INFERRED`
- *…and 27 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*