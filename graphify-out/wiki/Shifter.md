# Shifter

> God node · 366 connections · `src/core/Shifter.hpp`

**Community:** [Community 5](Community_5.md)

## Connections by Relation

### contains
- Shifter.hpp `EXTRACTED`
- Shifter.hpp `EXTRACTED`
- GlueProbe `EXTRACTED`
- ColorWrite `EXTRACTED`
- ScrollWrite `EXTRACTED`
- LateWrite `EXTRACTED`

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
- *…and 76 more `defines` connection(s) not listed (lowest-degree first to go)*

### inherits
- GlueView `EXTRACTED`

### method
- Shifter::glueSelfTest() `EXTRACTED`
- .geometry() `EXTRACTED`
- .hasNativeFrame() `EXTRACTED`
- .width() `EXTRACTED`
- .height() `EXTRACTED`
- Shifter::renderGlueFrame() `EXTRACTED`
- Shifter::endVideoLine() `EXTRACTED`
- .wakestate() `EXTRACTED`
- .pixels() `EXTRACTED`
- .write8Impl() `EXTRACTED`
- .read8() `EXTRACTED`
- .renderLine() `EXTRACTED`
- .serialize() `EXTRACTED`
- Shifter::finishFrame() `EXTRACTED`
- .stColorToArgb() `EXTRACTED`
- .renderGlueFrame() `EXTRACTED`
- .nativeTiming() `EXTRACTED`
- .presentVidelFrame() `EXTRACTED`
- Shifter::beginFrame() `EXTRACTED`
- .serializeVidelFrame() `EXTRACTED`
- *…and 203 more `method` connection(s) not listed (lowest-degree first to go)*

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
- drawBeamInspector() `INFERRED`
- VideoWriteLog `EXTRACTED`
- In `EXTRACTED`
- .retargetTimerB() `INFERRED`
- .scheduleFrameEvents() `INFERRED`
- .mmioWrite8() `INFERRED`
- beginDraw() `INFERRED`
- Machine::finalizeFrame_() `INFERRED`
- loadAdoptingWakeState() `INFERRED`
- *…and 20 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*