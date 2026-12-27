#include "Engine/LoopEngine.h"
#include "Engine/Slicer.h"

#include <cmath>
#include <memory>
#include <string>

void check(bool condition, const std::string& message);
void checkNear(double actual, double expected, double tol, const std::string& message);

void runLoopEngineTests()
{
    using namespace looplab;

    auto snap = std::make_shared<PlaybackSnapshot>();
    AudioClip clip;
    clip.name = "tone";
    clip.sampleRate = 44100.0;
    clip.channels = { std::vector<float>(44100, 0.0f) };
    for (int i = 0; i < 44100; ++i)
        clip.channels[0][static_cast<size_t>(i)] = 0.4f * std::sin(2.0 * 3.141592653589793 * 220.0 * i / 44100.0);
    snap->clips.push_back(clip);
    snap->slices = sliceGrid(0, clip.numSamples(), 8);
    snap->steps = makeDefaultPattern(8, 1);
    snap->bars = 1;
    snap->outputGain = 1.0f;
    snap->swing = 0.0f;

    LoopEngine engine;
    engine.prepare(44100.0, 512);
    engine.setSnapshot(snap);
    engine.setGate(true);
    engine.setPreview(true);

    auto rendered = engine.renderLoop(44100.0, 120.0);
    check(rendered.size() == 2, "renderLoop returns stereo");
    const int expected = static_cast<int>(std::llround(2.0 * 44100.0)); // 1 bar at 120 BPM = 2 seconds
    check(static_cast<int>(rendered[0].size()) == expected, "1 bar at 120 BPM is 2 seconds");

    double energy = 0.0;
    for (float s : rendered[0])
        energy += static_cast<double>(s) * static_cast<double>(s);
    check(energy > 1.0, "rendered loop is not silent");

    std::vector<float> previewL(512, 0.0f), previewR(512, 0.0f);
    HostTiming previewTiming;
    previewTiming.sampleRate = 44100.0;
    previewTiming.bpm = 120.0;
    previewTiming.isPlaying = false;
    engine.process(previewL.data(), previewR.data(), 512, previewTiming);
    check(engine.currentStep() >= 0, "preview playback advances the current step");

    snap->outputGain = 0.0f;
    engine.setSnapshot(snap);
    auto silent = engine.renderLoop(44100.0, 120.0);
    double silentEnergy = 0.0;
    for (float s : silent[0])
        silentEnergy += std::abs(s);
    checkNear(silentEnergy, 0.0, 0.0001, "zero gain renders silence");

    LoopEngine stopped;
    stopped.prepare(44100.0, 256);
    snap->outputGain = 1.0f;
    stopped.setSnapshot(snap);
    stopped.setGate(true);
    stopped.setPreview(false);
    std::vector<float> left(256, 1.0f), right(256, 1.0f);
    HostTiming timing;
    timing.sampleRate = 44100.0;
    timing.bpm = 120.0;
    timing.isPlaying = false;
    timing.ppqPosition = 0.0;
    stopped.process(left.data(), right.data(), 256, timing);
    double stoppedEnergy = 0.0;
    for (float s : left)
        stoppedEnergy += std::abs(s);
    checkNear(stoppedEnergy, 0.0, 0.0001, "stopped host transport produces silence");

    LoopEngine clock;
    clock.prepare(44100.0, 256);
    clock.setSnapshot(snap);
    clock.setPreview(true);
    clock.advancePreviewClock(120.0, 0.0);
    check(clock.currentStep() == 0, "preview clock starts on the first step");
    clock.advancePreviewClock(120.0, 0.13);
    check(clock.currentStep() == 1, "preview clock advances to the next 16th");
}
