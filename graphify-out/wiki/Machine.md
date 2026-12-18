# Machine

> God node · 357 connections · `src/core/Machine.hpp`

**Community:** [Community 10](Community_10.md)

## Connections by Relation

### contains
- Machine.hpp `EXTRACTED`
- SessionConfig `EXTRACTED`
- StateBases `EXTRACTED`

### defines
- stateProbe `EXTRACTED`
- fiber_ `EXTRACTED`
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
- *…and 65 more `defines` connection(s) not listed (lowest-degree first to go)*

### method
- .serializeState() `EXTRACTED`
- .reset() `EXTRACTED`
- .machineType() `EXTRACTED`
- .hardReset() `EXTRACTED`
- .reconfigure() `EXTRACTED`
- Machine::installSchedulerCallbacks() `EXTRACTED`
- .restartLostSession_() `EXTRACTED`
- Machine::onHbl() `EXTRACTED`
- .stateMatchesSession_() `EXTRACTED`
- Machine::wireCrossbar() `EXTRACTED`
- .stepInstruction() `EXTRACTED`
- .saveState() `EXTRACTED`
- .loadStateBody_() `EXTRACTED`
- .parkedInInstruction() `EXTRACTED`
- .loadState() `EXTRACTED`
- .loadStateWithMedia() `EXTRACTED`
- .mouseEvent() `EXTRACTED`
- .appendMediaState_() `EXTRACTED`
- .scheduleFrameEvents() `EXTRACTED`
- .runFrame() `EXTRACTED`
- *…and 164 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- appInit() `INFERRED`
- loadContent() `INFERRED`
- MachineType `EXTRACTED`
- EscpPrinter `EXTRACTED`
- testTosImageLoad() `INFERRED`
- PortDevices `EXTRACTED`
- main() `INFERRED`
- runDueFrames() `INFERRED`
- CartridgeKey `EXTRACTED`
- EmuFiber `EXTRACTED`
- retro_run() `INFERRED`
- testStateLost() `INFERRED`
- PsgAdcTap `EXTRACTED`
- drawBeamInspector() `INFERRED`
- adoptStateMachine() `INFERRED`
- beginDraw() `INFERRED`
- testHostileStates() `INFERRED`
- testDataCycle030() `INFERRED`
- testDataCycleNested030() `INFERRED`
- string `EXTRACTED`
- *…and 65 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*