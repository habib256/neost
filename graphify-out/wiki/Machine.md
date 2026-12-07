# Machine

> God node · 350 connections · `src/core/Machine.hpp`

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
- .hardReset() `EXTRACTED`
- .reset() `EXTRACTED`
- .reconfigure() `EXTRACTED`
- Machine::installSchedulerCallbacks() `EXTRACTED`
- .machineType() `EXTRACTED`
- .restartLostSession_() `EXTRACTED`
- Machine::wireCrossbar() `EXTRACTED`
- .stateMatchesSession_() `EXTRACTED`
- .loadStateBody_() `EXTRACTED`
- .mouseEvent() `EXTRACTED`
- Machine::onHbl() `EXTRACTED`
- .loadStateWithMedia() `EXTRACTED`
- .appendMediaState_() `EXTRACTED`
- .parkedInInstruction() `EXTRACTED`
- .retargetTimerB() `EXTRACTED`
- .saveState() `EXTRACTED`
- .saveStateWithMedia() `EXTRACTED`
- .loadState() `EXTRACTED`
- .keyEvent() `EXTRACTED`
- *…and 181 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- FalconIde `EXTRACTED`
- loadContent() `INFERRED`
- MachineType `EXTRACTED`
- PortDevices `EXTRACTED`
- CartridgeKey `EXTRACTED`
- main() `INFERRED`
- EmuFiber `EXTRACTED`
- runDueFrames() `INFERRED`
- retro_run() `INFERRED`
- testStateLost() `INFERRED`
- PsgAdcTap `EXTRACTED`
- run() `INFERRED`
- adoptStateMachine() `INFERRED`
- FalconAudio `EXTRACTED`
- testHostileStates() `INFERRED`
- testFalconHostBusCycles() `INFERRED`
- testTtCback() `INFERRED`
- string `EXTRACTED`
- stepTimes() `INFERRED`
- runStops() `INFERRED`
- *…and 49 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*