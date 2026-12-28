# Machine

> God node · 383 connections · `src/core/Machine.hpp`

**Community:** [Community 10](Community_10.md)

## Connections by Relation

### contains
- Machine.hpp `EXTRACTED`
- HostInput `EXTRACTED`
- SessionConfig `EXTRACTED`
- DiskKeep `EXTRACTED`
- StateBases `EXTRACTED`
- DiskMark `EXTRACTED`

### defines
- inputTap_ `EXTRACTED`
- stateProbe `EXTRACTED`
- tbScheduledAt_ `EXTRACTED`
- frameStart_ `EXTRACTED`
- frameStartInit_ `EXTRACTED`
- frameEnd_ `EXTRACTED`
- renderLine_ `EXTRACTED`
- tbLine_ `EXTRACTED`
- hblLine_ `EXTRACTED`
- lineCarry_ `EXTRACTED`
- v2ShortLine_ `EXTRACTED`
- vblDone_ `EXTRACTED`
- v2_ `EXTRACTED`
- lineLenOn_ `EXTRACTED`
- curLineLen_ `EXTRACTED`
- cpl_ `EXTRACTED`
- lpf_ `EXTRACTED`
- disp_ `EXTRACTED`
- deEnd_ `EXTRACTED`
- dispStart_ `EXTRACTED`
- *…and 67 more `defines` connection(s) not listed (lowest-degree first to go)*

### method
- .serializeState() `EXTRACTED`
- .reset() `EXTRACTED`
- .machineType() `EXTRACTED`
- .hardReset() `EXTRACTED`
- .reconfigure() `EXTRACTED`
- Machine::installSchedulerCallbacks() `EXTRACTED`
- .restartLostSession_() `EXTRACTED`
- .stepInstruction() `EXTRACTED`
- .saveState() `EXTRACTED`
- Machine::onHbl() `EXTRACTED`
- .loadState() `EXTRACTED`
- .stateMatchesSession_() `EXTRACTED`
- Machine::wireCrossbar() `EXTRACTED`
- .mouseEvent() `EXTRACTED`
- .loadStateBody_() `EXTRACTED`
- .parkedInInstruction() `EXTRACTED`
- .loadStateWithMedia() `EXTRACTED`
- .appendMediaState_() `EXTRACTED`
- .keyEvent() `EXTRACTED`
- .scheduleFrameEvents() `EXTRACTED`
- *…and 177 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- appInit() `INFERRED`
- MachineType `EXTRACTED`
- loadContent() `INFERRED`
- EscpPrinter `EXTRACTED`
- main() `INFERRED`
- runDueFrames() `INFERRED`
- testTosImageLoad() `INFERRED`
- PortDevices `EXTRACTED`
- CartridgeKey `EXTRACTED`
- EmuFiber `EXTRACTED`
- retro_run() `INFERRED`
- testStateLost() `INFERRED`
- PsgAdcTap `EXTRACTED`
- .stepBack() `INFERRED`
- drawBeamInspector() `INFERRED`
- adoptStateMachine() `INFERRED`
- beginDraw() `INFERRED`
- testHostileStates() `INFERRED`
- testDataCycle030() `INFERRED`
- testDataCycleNested030() `INFERRED`
- *…and 73 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*