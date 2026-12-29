# Shifter

> God node · 342 connections · `src/core/Shifter.hpp`

**Community:** [Community 5](Community_5.md)

## Connections by Relation

### contains
- Shifter.hpp `EXTRACTED`
- GlueProbe `EXTRACTED`
- ColorWrite `EXTRACTED`
- ScrollWrite `EXTRACTED`
- LateWrite `EXTRACTED`

### defines
- liveFrameClock_ `EXTRACTED`
- PixelFeed `EXTRACTED`
- beamClock_ `EXTRACTED`
- Mode `EXTRACTED`
- hblShorten_ `EXTRACTED`
- ttFrame_ `EXTRACTED`
- videlFrame_ `EXTRACTED`
- videlCadence_ `EXTRACTED`
- videlHz_ `EXTRACTED`
- ttGeometry_ `EXTRACTED`
- ttResolution_ `EXTRACTED`
- ttDepth_ `EXTRACTED`
- ttPitch_ `EXTRACTED`
- ttWidth_ `EXTRACTED`
- ttDrawLine_ `EXTRACTED`
- ttDrawPixel_ `EXTRACTED`
- ttFrameBase_ `EXTRACTED`
- ttHeldColor_ `EXTRACTED`
- ttScreenReadable_ `EXTRACTED`
- ttRaster_ `EXTRACTED`
- *…and 76 more `defines` connection(s) not listed (lowest-degree first to go)*

### inherits
- GlueView `EXTRACTED`

### method
- Shifter::glueSelfTest() `EXTRACTED`
- .geometry() `EXTRACTED`
- .hasNativeFrame() `EXTRACTED`
- .width() `EXTRACTED`
- Shifter::renderGlueFrame() `EXTRACTED`
- .height() `EXTRACTED`
- Shifter::endVideoLine() `EXTRACTED`
- .wakestate() `EXTRACTED`
- .pixels() `EXTRACTED`
- .write8Impl() `EXTRACTED`
- .read8() `EXTRACTED`
- .serialize() `EXTRACTED`
- .renderLine() `EXTRACTED`
- Shifter::finishFrame() `EXTRACTED`
- .stColorToArgb() `EXTRACTED`
- .nativeTiming() `EXTRACTED`
- .presentVidelFrame() `EXTRACTED`
- Shifter::beginFrame() `EXTRACTED`
- .serializeVidelFrame() `EXTRACTED`
- .rowPalettes() `EXTRACTED`
- *…and 181 more `method` connection(s) not listed (lowest-degree first to go)*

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
- .scheduleFrameEvents() `INFERRED`
- VideoWriteLog `EXTRACTED`
- In `EXTRACTED`
- .retargetTimerB() `INFERRED`
- beginDraw() `INFERRED`
- .mmioWrite8() `INFERRED`
- Machine::finalizeFrame_() `INFERRED`
- loadAdoptingWakeState() `INFERRED`
- *…and 19 more `references` connection(s) not listed (lowest-degree first to go)*

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*