# Machine

> God node · 355 connections · `src/core/Machine.hpp`

**Community:** [Community 10](Community_10.md)

## Connections by Relation

### contains
- Machine.hpp `EXTRACTED`
- Machine.hpp `EXTRACTED`
- SessionConfig `EXTRACTED`
- StateBases `EXTRACTED`

### defines
- stateProbe `EXTRACTED`
- kParkedReason `EXTRACTED`
- kSessionCfgSize `EXTRACTED`
- kAcsiTargets `EXTRACTED`
- kStateHeaderSize `EXTRACTED`
- bus `EXTRACTED`
- shifter `EXTRACTED`
- psg `EXTRACTED`
- dmasnd `EXTRACTED`
- blitter `EXTRACTED`
- glue `EXTRACTED`
- mfp `EXTRACTED`
- mfpTt `EXTRACTED`
- ikbd `EXTRACTED`
- fdc `EXTRACTED`
- rtc `EXTRACTED`
- midi `EXTRACTED`
- cpu `EXTRACTED`
- gemdos `EXTRACTED`
- scc `EXTRACTED`
- *…and 56 more `defines` connection(s) not listed (lowest-degree first to go)*

### method
- .serializeState() `EXTRACTED`
- .reset() `EXTRACTED`
- .hardReset() `EXTRACTED`
- .reconfigure() `EXTRACTED`
- .machineType() `EXTRACTED`
- Machine::installSchedulerCallbacks() `EXTRACTED`
- .restartLostSession_() `EXTRACTED`
- .stateMatchesSession_() `EXTRACTED`
- Machine::wireCrossbar() `EXTRACTED`
- .loadStateBody_() `EXTRACTED`
- Machine::onHbl() `EXTRACTED`
- .saveState() `EXTRACTED`
- .loadStateWithMedia() `EXTRACTED`
- .mouseEvent() `EXTRACTED`
- .appendMediaState_() `EXTRACTED`
- .loadState() `EXTRACTED`
- .parkedInInstruction() `EXTRACTED`
- .retargetTimerB() `EXTRACTED`
- .saveStateWithMedia() `EXTRACTED`
- .keyEvent() `EXTRACTED`
- *…and 181 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- FalconIde `EXTRACTED`
- loadContent() `INFERRED`
- MachineType `EXTRACTED`
- testTosImageLoad() `INFERRED`
- PortDevices `EXTRACTED`
- CartridgeKey `EXTRACTED`
- main() `INFERRED`
- EmuFiber `EXTRACTED`
- retro_run() `INFERRED`
- runDueFrames() `INFERRED`
- run() `INFERRED`
- testStateLost() `INFERRED`
- PsgAdcTap `EXTRACTED`
- adoptStateMachine() `INFERRED`
- FalconAudio `EXTRACTED`
- testHostileStates() `INFERRED`
- testDataCycle030() `INFERRED`
- testDataCycleNested030() `INFERRED`
- testFalconHostBusCycles() `INFERRED`
- testTtCback() `INFERRED`
- *…and 54 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*