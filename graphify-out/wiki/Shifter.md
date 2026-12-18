# Shifter

> God node · 334 connections · `src/core/Shifter.hpp`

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
- kVideoAddrMask `EXTRACTED`
- *…and 74 more `defines` connection(s) not listed (lowest-degree first to go)*

### inherits
- GlueView `EXTRACTED`

### method
- Shifter::glueSelfTest() `EXTRACTED`
- .geometry() `EXTRACTED`
- Shifter::renderGlueFrame() `EXTRACTED`
- .hasNativeFrame() `EXTRACTED`
- .write8() `EXTRACTED`
- .width() `EXTRACTED`
- .wakestate() `EXTRACTED`
- .height() `EXTRACTED`
- Shifter::endVideoLine() `EXTRACTED`
- .read8() `EXTRACTED`
- .pixels() `EXTRACTED`
- .serialize() `EXTRACTED`
- .renderLine() `EXTRACTED`
- .presentVidelFrame() `EXTRACTED`
- Shifter::finishFrame() `EXTRACTED`
- .serializeVidelFrame() `EXTRACTED`
- Shifter::writeVideoCounterByte() `EXTRACTED`
- .resizeFor() `EXTRACTED`
- .nativeTiming() `EXTRACTED`
- Shifter::stepPixelModel() `EXTRACTED`
- *…and 182 more `method` connection(s) not listed (lowest-degree first to go)*

### references
- appInit() `INFERRED`
- loadContent() `INFERRED`
- .reset() `INFERRED`
- VideoGlue `EXTRACTED`
- .hardReset() `INFERRED`
- Machine::installSchedulerCallbacks() `INFERRED`
- App::applyConfig() `INFERRED`
- VideoCounter `EXTRACTED`
- ShifterPixels `EXTRACTED`
- applyRequests() `INFERRED`
- Machine::onHbl() `INFERRED`
- .scheduleFrameEvents() `INFERRED`
- In `EXTRACTED`
- .retargetTimerB() `INFERRED`
- .mmioWrite8() `INFERRED`
- Machine::finalizeFrame_() `INFERRED`
- loadAdoptingWakeState() `INFERRED`
- Machine::onTimerB() `INFERRED`
- loadWithSavedWakeState() `INFERRED`
- .timerBEdgeCycle() `INFERRED`
- *…and 12 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*