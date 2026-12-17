# Machine

> God node · 351 connections · `src/core/Machine.hpp`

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
- nf `EXTRACTED`
- gemdos `EXTRACTED`
- *…and 64 more `defines` connection(s) not listed (lowest-degree first to go)*

### method
- .serializeState() `EXTRACTED`
- .reset() `EXTRACTED`
- .hardReset() `EXTRACTED`
- .machineType() `EXTRACTED`
- .reconfigure() `EXTRACTED`
- Machine::installSchedulerCallbacks() `EXTRACTED`
- .restartLostSession_() `EXTRACTED`
- Machine::onHbl() `EXTRACTED`
- .stateMatchesSession_() `EXTRACTED`
- Machine::wireCrossbar() `EXTRACTED`
- .saveState() `EXTRACTED`
- .loadStateBody_() `EXTRACTED`
- .loadState() `EXTRACTED`
- .loadStateWithMedia() `EXTRACTED`
- .mouseEvent() `EXTRACTED`
- .appendMediaState_() `EXTRACTED`
- .parkedInInstruction() `EXTRACTED`
- .scheduleFrameEvents() `EXTRACTED`
- .runFrame() `EXTRACTED`
- .retargetTimerB() `EXTRACTED`
- *…and 161 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- loadContent() `INFERRED`
- MachineType `EXTRACTED`
- EscpPrinter `EXTRACTED`
- testTosImageLoad() `INFERRED`
- PortDevices `EXTRACTED`
- main() `INFERRED`
- CartridgeKey `EXTRACTED`
- runDueFrames() `INFERRED`
- EmuFiber `EXTRACTED`
- retro_run() `INFERRED`
- run() `INFERRED`
- testStateLost() `INFERRED`
- PsgAdcTap `EXTRACTED`
- stepTimes() `INFERRED`
- adoptStateMachine() `INFERRED`
- testHostileStates() `INFERRED`
- testDataCycle030() `INFERRED`
- testDataCycleNested030() `INFERRED`
- string `EXTRACTED`
- FalconAudio `EXTRACTED`
- *…and 63 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*