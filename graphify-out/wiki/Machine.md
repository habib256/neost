# Machine

> God node · 389 connections · `src/core/Machine.hpp`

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
- nf `EXTRACTED`
- gemdos `EXTRACTED`
- *…and 64 more `defines` connection(s) not listed (lowest-degree first to go)*

### method
- .serializeState() `EXTRACTED`
- .reset() `EXTRACTED`
- .hardReset() `EXTRACTED`
- .reconfigure() `EXTRACTED`
- .machineType() `EXTRACTED`
- Machine::installSchedulerCallbacks() `EXTRACTED`
- .restartLostSession_() `EXTRACTED`
- Machine::onHbl() `EXTRACTED`
- .stateMatchesSession_() `EXTRACTED`
- Machine::wireCrossbar() `EXTRACTED`
- .saveState() `EXTRACTED`
- .loadStateBody_() `EXTRACTED`
- .loadStateWithMedia() `EXTRACTED`
- .mouseEvent() `EXTRACTED`
- .loadState() `EXTRACTED`
- .appendMediaState_() `EXTRACTED`
- .parkedInInstruction() `EXTRACTED`
- .scheduleFrameEvents() `EXTRACTED`
- .retargetTimerB() `EXTRACTED`
- .saveStateWithMedia() `EXTRACTED`
- *…and 187 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- loadContent() `INFERRED`
- MachineType `EXTRACTED`
- EscpPrinter `EXTRACTED`
- testTosImageLoad() `INFERRED`
- CartridgeKey `EXTRACTED`
- PortDevices `EXTRACTED`
- main() `INFERRED`
- runDueFrames() `INFERRED`
- EmuFiber `EXTRACTED`
- retro_run() `INFERRED`
- run() `INFERRED`
- testStateLost() `INFERRED`
- PsgAdcTap `EXTRACTED`
- stepTimes() `INFERRED`
- adoptStateMachine() `INFERRED`
- FalconAudio `EXTRACTED`
- testHostileStates() `INFERRED`
- testDataCycle030() `INFERRED`
- testDataCycleNested030() `INFERRED`
- string `EXTRACTED`
- *…and 74 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*