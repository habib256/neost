# Shifter

> God node · 264 connections · `src/core/Shifter.hpp`

**Community:** [Community 5](Community_5.md)

## Connections by Relation

### contains
- Shifter.hpp `EXTRACTED`
- GlueProbe `EXTRACTED`
- FrameGeometry `EXTRACTED`
- ColorWrite `EXTRACTED`
- ScrollWrite `EXTRACTED`

### defines
- liveFrameClock_ `EXTRACTED`
- Mode `EXTRACTED`
- beamClock_ `EXTRACTED`
- hblShorten_ `EXTRACTED`
- kFalconMaxWidth `EXTRACTED`
- kFalconMaxHeight `EXTRACTED`
- videoBase `EXTRACTED`
- palette `EXTRACTED`
- sync `EXTRACTED`
- hwScrollCount `EXTRACTED`
- hwScrollPrefetch `EXTRACTED`
- lineWidth `EXTRACTED`
- hwScrollReg8264_ `EXTRACTED`
- steBorderFlag_ `EXTRACTED`
- newSteBorderFlag_ `EXTRACTED`
- noscroll_ `EXTRACTED`
- vc_ `EXTRACTED`
- newHwScrollCount_ `EXTRACTED`
- newHwScrollPrefetch_ `EXTRACTED`
- newLineWidth_ `EXTRACTED`
- *…and 58 more `defines` connection(s) not listed (lowest-degree first to go)*

### inherits
- GlueView `EXTRACTED`

### method
- Shifter::glueSelfTest() `EXTRACTED`
- .geometry() `EXTRACTED`
- .write8() `EXTRACTED`
- .hasNativeFrame() `EXTRACTED`
- .serializeVidelFrame() `EXTRACTED`
- .read8() `EXTRACTED`
- .renderLine() `EXTRACTED`
- .serialize() `EXTRACTED`
- .width() `EXTRACTED`
- .pixels() `EXTRACTED`
- Shifter::endVideoLine() `EXTRACTED`
- .geometryFor() `EXTRACTED`
- Shifter::renderGlueFrame() `EXTRACTED`
- Shifter::finishVidelFrame() `EXTRACTED`
- .height() `EXTRACTED`
- .nativeTiming() `EXTRACTED`
- Shifter::beginFrame() `EXTRACTED`
- .resizeFor() `EXTRACTED`
- .videoCounter() `EXTRACTED`
- Shifter::spec512SelfTest() `EXTRACTED`
- *…and 138 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- VideoGlue `EXTRACTED`
- .reset() `INFERRED`
- .hardReset() `INFERRED`
- Machine::installSchedulerCallbacks() `INFERRED`
- VideoCounter `EXTRACTED`
- Machine::onHbl() `INFERRED`
- .retargetTimerB() `INFERRED`
- .mmioWrite8() `INFERRED`
- .scheduleFrameEvents() `INFERRED`
- Machine::onTimerB() `INFERRED`
- Machine::finalizeFrame_() `INFERRED`
- .timerBEdgeCycle() `INFERRED`
- .Rig() `INFERRED`
- function `EXTRACTED`
- .wrShifter() `INFERRED`
- .timerBPosLine() `INFERRED`
- .wireDmaFetchWindow() `INFERRED`
- vector `EXTRACTED`
- Geometry `EXTRACTED`
- .edge() `INFERRED`
- *…and 2 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*