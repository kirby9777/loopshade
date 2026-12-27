#pragma once

#include "Engine/Types.h"

#include <atomic>
#include <memory>
#include <vector>

namespace looplab
{

struct PlaybackSnapshot
{
    std::vector<AudioClip> clips;
    std::vector<Slice> slices;
    std::vector<Step> steps;
    float swing = 0.0f;
    int bars = 1;
    float outputGain = 1.0f;
};

struct HostTiming
{
    double sampleRate = 44100.0;
    double bpm = 120.0;
    double ppqPosition = 0.0;
    bool isPlaying = false;
    int numSamples = 0;
};

class LoopEngine
{
public:
    void prepare(double sampleRate, int maxBlockSize);
    void reset();
    void setSnapshot(std::shared_ptr<const PlaybackSnapshot> snapshot);
    void setPreview(bool shouldPreview);
    void setGate(bool shouldPlay);
    void setTranspose(int semitones);

    bool isPreviewing() const { return preview; }
    double previewPpq() const { return previewPpqPosition; }
    int currentStep() const { return lastTriggeredStep.load(); }
    double currentPpq() const { return lastPpq.load(); }
    void advancePreviewClock(double bpm, double deltaSeconds);

    // Mixes the loop into a stereo buffer. Existing buffer contents are replaced.
    void process(float* left, float* right, int numSamples, const HostTiming& timing);

    // Renders exactly `bars` of the current snapshot at the given tempo.
    std::vector<std::vector<float>> renderLoop(double sampleRate, double bpm) const;

private:
    struct Voice
    {
        bool active = false;
        int sliceIndex = -1;
        double position = 0.0;
        double increment = 1.0;
        float gain = 1.0f;
        bool reverse = false;
        int age = 0;
        int fadeInRemaining = 0;
        int fadeOutRemaining = 0;
        int fadeOutTotal = 1;
    };

    void startVoice(const PlaybackSnapshot& snap, const Step& step, int transpose, double hostRate);
    void mixVoices(const PlaybackSnapshot& snap, float* left, float* right, int numSamples, double hostRate);
    int findStepAtPpq(const PlaybackSnapshot& snap, double ppqInLoop) const;
    double loopLengthPpq(const PlaybackSnapshot& snap) const;
    double stepStartPpq(int stepIndex, float swing) const;

    std::shared_ptr<const PlaybackSnapshot> snapshot;
    std::vector<Voice> voices;
    double sampleRate = 44100.0;
    int fadeSamples = 64;
    bool preview = false;
    bool gate = true;
    int transpose = 0;
    double previewPpqPosition = 0.0;
    std::atomic<int> lastTriggeredStep { -1 };
    std::atomic<double> lastPpq { -1.0 };
    int voiceAge = 0;
};

} // namespace looplab
