# Shifter

> God node · 330 connections · `src/core/Shifter.hpp`

**Community:** [Community 5](Community_5.md)

## Connections by Relation

### contains
- Shifter.hpp `EXTRACTED`
- GlueProbe `EXTRACTED`
- ColorWrite `EXTRACTED`
- ScrollWrite `EXTRACTED`

### defines
- liveFrameClock_ `EXTRACTED`
- PixelFeed `EXTRACTED`
- beamClock_ `EXTRACTED`
- Mode `EXTRACTED`
- hblShorten_ `EXTRACTED`
- nativeVidelLeft_ `EXTRACTED`
- nativeVidelRight_ `EXTRACTED`
- curH_ `EXTRACTED`
- curW_ `EXTRACTED`
- curAH_ `EXTRACTED`
- activeX_ `EXTRACTED`
- activeY_ `EXTRACTED`
- frameMode_ `EXTRACTED`
- frameStartRes_ `EXTRACTED`
- frameSync_ `EXTRACTED`
- nativeFrame_ `EXTRACTED`
- lineGeom_ `EXTRACTED`
- kFalconMaxWidth `EXTRACTED`
- kFalconMaxHeight `EXTRACTED`
- videoBase `EXTRACTED`
- *…and 75 more `defines` connection(s) not listed (lowest-degree first to go)*

### inherits
- GlueView `EXTRACTED`

### method
- .geometry() `EXTRACTED`
- Shifter::glueSelfTest() `EXTRACTED`
- .hasNativeFrame() `EXTRACTED`
- .width() `EXTRACTED`
- Shifter::renderGlueFrame() `EXTRACTED`
- .height() `EXTRACTED`
- .wakestate() `EXTRACTED`
- Shifter::endVideoLine() `EXTRACTED`
- .pixels() `EXTRACTED`
- .write8Impl() `EXTRACTED`
- .read8() `EXTRACTED`
- .serialize() `EXTRACTED`
- .renderLine() `EXTRACTED`
- Shifter::finishFrame() `EXTRACTED`
- .presentVidelFrame() `EXTRACTED`
- .serializeVidelFrame() `EXTRACTED`
- .stColorToArgb() `EXTRACTED`
- Shifter::writeVideoCounterByte() `EXTRACTED`
- Shifter::beginFrame() `EXTRACTED`
- .resizeFor() `EXTRACTED`
- *…and 174 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- appInit() `INFERRED`
- loadContent() `INFERRED`
- VideoGlue `EXTRACTED`
- .reset() `INFERRED`
- .hardReset() `INFERRED`
- Machine::installSchedulerCallbacks() `INFERRED`
- App::applyConfig() `INFERRED`
- VideoCounter `EXTRACTED`
- ShifterPixels `EXTRACTED`
- applyRequests() `INFERRED`
- Machine::onHbl() `INFERRED`
- drawBeamInspector() `INFERRED`
- .scheduleFrameEvents() `INFERRED`
- VideoWriteLog `EXTRACTED`
- In `EXTRACTED`
- .retargetTimerB() `INFERRED`
- .mmioWrite8() `INFERRED`
- beginDraw() `INFERRED`
- Machine::finalizeFrame_() `INFERRED`
- loadAdoptingWakeState() `INFERRED`
- *…and 16 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*