# Machine

> God node · 311 connections · `src/core/Machine.hpp`

**Community:** [Community 10](Community_10.md)

## Connections by Relation

### contains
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
- .stateHeaderOk() `EXTRACTED`
- Machine::wireCrossbar() `EXTRACTED`
- .saveStateWithMedia() `EXTRACTED`
- .mouseEvent() `EXTRACTED`
- Machine::onHbl() `EXTRACTED`
- .saveState() `EXTRACTED`
- .loadState() `EXTRACTED`
- .loadStateWithMedia() `EXTRACTED`
- .loadStateBody_() `EXTRACTED`
- .runFrame() `EXTRACTED`
- .parkedInInstruction() `EXTRACTED`
- .retargetTimerB() `EXTRACTED`
- .keyEvent() `EXTRACTED`
- *…and 141 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- FalconIde `EXTRACTED`
- MachineType `EXTRACTED`
- loadContent() `INFERRED`
- testTosImageLoad() `INFERRED`
- PortDevices `EXTRACTED`
- CartridgeKey `EXTRACTED`
- main() `INFERRED`
- EmuFiber `EXTRACTED`
- runDueFrames() `INFERRED`
- retro_run() `INFERRED`
- testStateLost() `INFERRED`
- run() `INFERRED`
- PsgAdcTap `EXTRACTED`
- adoptStateMachine() `INFERRED`
- testHostileStates() `INFERRED`
- testDataCycle030() `INFERRED`
- testDataCycleNested030() `INFERRED`
- FalconAudio `EXTRACTED`
- testFalconHostBusCycles() `INFERRED`
- testTtCback() `INFERRED`
- *…and 51 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*