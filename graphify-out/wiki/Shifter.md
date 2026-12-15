# Shifter

> God node · 329 connections · `src/core/Shifter.hpp`

**Community:** [Community 5](Community_5.md)

## Connections by Relation

### contains
- Shifter.hpp `EXTRACTED`
- Shifter.hpp `EXTRACTED`
- GlueProbe `EXTRACTED`
- ColorWrite `EXTRACTED`
- ScrollWrite `EXTRACTED`

### defines
- liveFrameClock_ `EXTRACTED`
- PixelFeed `EXTRACTED`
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
- *…and 74 more `defines` connection(s) not listed (lowest-degree first to go)*

### inherits
- GlueView `EXTRACTED`

### method
- Shifter::glueSelfTest() `EXTRACTED`
- .geometry() `EXTRACTED`
- Shifter::renderGlueFrame() `EXTRACTED`
- .hasNativeFrame() `EXTRACTED`
- .width() `EXTRACTED`
- .write8() `EXTRACTED`
- .height() `EXTRACTED`
- Shifter::endVideoLine() `EXTRACTED`
- .pixels() `EXTRACTED`
- .read8() `EXTRACTED`
- .renderLine() `EXTRACTED`
- .wakestate() `EXTRACTED`
- .serialize() `EXTRACTED`
- Shifter::finishFrame() `EXTRACTED`
- .presentVidelFrame() `EXTRACTED`
- .serializeVidelFrame() `EXTRACTED`
- Shifter::writeVideoCounterByte() `EXTRACTED`
- .resizeFor() `EXTRACTED`
- .nativeTiming() `EXTRACTED`
- Shifter::stepPixelModel() `EXTRACTED`
- *…and 181 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- loadContent() `INFERRED`
- VideoGlue `EXTRACTED`
- .reset() `INFERRED`
- .hardReset() `INFERRED`
- Machine::installSchedulerCallbacks() `INFERRED`
- VideoCounter `EXTRACTED`
- ShifterPixels `EXTRACTED`
- Machine::onHbl() `INFERRED`
- .scheduleFrameEvents() `INFERRED`
- In `EXTRACTED`
- .retargetTimerB() `INFERRED`
- .mmioWrite8() `INFERRED`
- Machine::finalizeFrame_() `INFERRED`
- Machine::onTimerB() `INFERRED`
- loadWithSavedWakeState() `INFERRED`
- .timerBEdgeCycle() `INFERRED`
- .Rig() `INFERRED`
- function `EXTRACTED`
- .wrShifter() `INFERRED`
- .timerBPosLine() `INFERRED`
- *…and 8 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*