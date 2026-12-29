# Machine

> God node · 386 connections · `src/core/Machine.hpp`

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
- tbiLine_ `EXTRACTED`
- tbiNextHigh_ `EXTRACTED`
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
- *…and 67 more `defines` connection(s) not listed (lowest-degree first to go)*

### method
- .reset() `EXTRACTED`
- .serializeState() `EXTRACTED`
- .machineType() `EXTRACTED`
- .hardReset() `EXTRACTED`
- .reconfigure() `EXTRACTED`
- Machine::installSchedulerCallbacks() `EXTRACTED`
- .restartLostSession_() `EXTRACTED`
- .stepInstruction() `EXTRACTED`
- .saveState() `EXTRACTED`
- .loadState() `EXTRACTED`
- Machine::onHbl() `EXTRACTED`
- .stateMatchesSession_() `EXTRACTED`
- Machine::wireCrossbar() `EXTRACTED`
- .mouseEvent() `EXTRACTED`
- .loadStateBody_() `EXTRACTED`
- .parkedInInstruction() `EXTRACTED`
- .loadStateWithMedia() `EXTRACTED`
- .appendMediaState_() `EXTRACTED`
- .keyEvent() `EXTRACTED`
- .scheduleFrameEvents() `EXTRACTED`
- *…and 178 more `method` connection(s) not listed (lowest-degree first to go)*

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
- *…and 75 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*