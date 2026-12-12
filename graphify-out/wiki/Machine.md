# Machine

> God node · 358 connections · `src/core/Machine.hpp`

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
- *…and 63 more `defines` connection(s) not listed (lowest-degree first to go)*

### method
- .serializeState() `EXTRACTED`
- .hardReset() `EXTRACTED`
- .reconfigure() `EXTRACTED`
- .machineType() `EXTRACTED`
- .reset() `EXTRACTED`
- Machine::installSchedulerCallbacks() `EXTRACTED`
- .restartLostSession_() `EXTRACTED`
- Machine::onHbl() `EXTRACTED`
- .stateMatchesSession_() `EXTRACTED`
- Machine::wireCrossbar() `EXTRACTED`
- .loadStateWithMedia() `EXTRACTED`
- .mouseEvent() `EXTRACTED`
- .loadStateBody_() `EXTRACTED`
- .appendMediaState_() `EXTRACTED`
- .scheduleFrameEvents() `EXTRACTED`
- .parkedInInstruction() `EXTRACTED`
- .retargetTimerB() `EXTRACTED`
- .saveState() `EXTRACTED`
- .saveStateWithMedia() `EXTRACTED`
- .loadState() `EXTRACTED`
- *…and 187 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- FalconIde `EXTRACTED`
- loadContent() `INFERRED`
- MachineType `EXTRACTED`
- EscpPrinter `EXTRACTED`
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
- string `EXTRACTED`
- testFalconHostBusCycles() `INFERRED`
- runStops() `INFERRED`
- loadWithSavedWakeState() `INFERRED`
- *…and 44 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*