#include "Engine/LoopEngine.h"

#include <cmath>

namespace looplab
{
namespace
{
float readClip(const AudioClip& clip, int channel, double position, bool reverse, int start, int end)
{
    const int length = std::max(0, end - start);
    if (length <= 1)
        return 0.0f;

    double local = position;
    if (reverse)
        local = static_cast<double>(length - 1) - position;

    if (local < 0.0 || local >= static_cast<double>(length - 1))
        return 0.0f;

    const int i0 = start + static_cast<int>(local);
    const int i1 = std::min(end - 1, i0 + 1);
    const float frac = static_cast<float>(local - std::floor(local));
    const float a = clip.sampleAt(channel, i0);
    const float b = clip.sampleAt(channel, i1);
    return a + (b - a) * frac;
}
} // namespace

void LoopEngine::prepare(double newSampleRate, int /*maxBlockSize*/)
{
    sampleRate = newSampleRate > 1.0 ? newSampleRate : 44100.0;
    fadeSamples = std::max(16, static_cast<int>(sampleRate * 0.003));
    voices.assign(static_cast<size_t>(kMaxVoices), Voice{});
    reset();
}

void LoopEngine::reset()
{
    for (auto& v : voices)
        v = Voice{};
    lastTriggeredStep.store(-1);
    lastPpq.store(-1.0);
    previewPpqPosition = 0.0;
}

void LoopEngine::setSnapshot(std::shared_ptr<const PlaybackSnapshot> next)
{
    snapshot = std::move(next);
}

void LoopEngine::setPreview(bool shouldPreview)
{
    if (preview && !shouldPreview)
        previewPpqPosition = 0.0;
    preview = shouldPreview;
}

void LoopEngine::setGate(bool shouldPlay)
{
    gate = shouldPlay;
}

void LoopEngine::setTranspose(int semitones)
{
    transpose = std::max(-24, std::min(24, semitones));
}

double LoopEngine::loopLengthPpq(const PlaybackSnapshot& snap) const
{
    return static_cast<double>(clampBars(snap.bars)) * 4.0;
}

double LoopEngine::stepStartPpq(int stepIndex, float swing) const
{
    const double base = static_cast<double>(stepIndex) * 0.25; // 16th notes
    if ((stepIndex % 2) == 1)
        return base + static_cast<double>(clampf(swing, 0.0f, 1.0f)) * 0.12;
    return base;
}

int LoopEngine::findStepAtPpq(const PlaybackSnapshot& snap, double ppqInLoop) const
{
    const int n = static_cast<int>(snap.steps.size());
    if (n <= 0)
        return -1;

    int found = n - 1;
    for (int i = 0; i < n; ++i)
    {
        const double start = stepStartPpq(i, snap.swing);
        const double next = (i + 1 < n) ? stepStartPpq(i + 1, snap.swing) : loopLengthPpq(snap);
        if (ppqInLoop >= start && ppqInLoop < next)
            return i;
        if (ppqInLoop >= start)
            found = i;
    }
    return found;
}

void LoopEngine::startVoice(const PlaybackSnapshot& snap, const Step& step, int extraTranspose, double hostRate)
{
    if (!step.isActive())
        return;
    if (step.sliceIndex < 0 || step.sliceIndex >= static_cast<int>(snap.slices.size()))
        return;

    const auto& slice = snap.slices[static_cast<size_t>(step.sliceIndex)];
    if (slice.sampleIndex < 0 || slice.sampleIndex >= static_cast<int>(snap.clips.size()))
        return;

    const auto& clip = snap.clips[static_cast<size_t>(slice.sampleIndex)];
    if (slice.length() <= 1 || clip.numSamples() <= 1)
        return;

    int slot = -1;
    int oldest = 0;
    for (int i = 0; i < static_cast<int>(voices.size()); ++i)
    {
        if (!voices[static_cast<size_t>(i)].active)
        {
            slot = i;
            break;
        }
        if (voices[static_cast<size_t>(i)].age < voices[static_cast<size_t>(oldest)].age)
            oldest = i;
    }
    if (slot < 0)
        slot = oldest;

    const double clipRate = clip.sampleRate > 1.0 ? clip.sampleRate : hostRate;
    const float semis = step.pitchSemitones + static_cast<float>(extraTranspose);
    const double pitchRatio = std::pow(2.0, static_cast<double>(semis) / 12.0);

    auto& voice = voices[static_cast<size_t>(slot)];
    voice.active = true;
    voice.sliceIndex = step.sliceIndex;
    voice.position = 0.0;
    voice.increment = (clipRate / hostRate) * pitchRatio;
    voice.gain = step.gain;
    voice.reverse = step.reverse;
    voice.age = ++voiceAge;
    voice.fadeInRemaining = fadeSamples;
    voice.fadeOutRemaining = 0;
    voice.fadeOutTotal = fadeSamples;
}

void LoopEngine::mixVoices(const PlaybackSnapshot& snap, float* left, float* right, int numSamples, double hostRate)
{
    for (int i = 0; i < numSamples; ++i)
    {
        float outL = 0.0f;
        float outR = 0.0f;

        for (auto& voice : voices)
        {
            if (!voice.active)
                continue;
            if (voice.sliceIndex < 0 || voice.sliceIndex >= static_cast<int>(snap.slices.size()))
            {
                voice.active = false;
                continue;
            }

            const auto& slice = snap.slices[static_cast<size_t>(voice.sliceIndex)];
            if (slice.sampleIndex < 0 || slice.sampleIndex >= static_cast<int>(snap.clips.size()))
            {
                voice.active = false;
                continue;
            }

            const auto& clip = snap.clips[static_cast<size_t>(slice.sampleIndex)];
            const int length = slice.length();
            if (voice.position >= static_cast<double>(length))
            {
                voice.active = false;
                continue;
            }

            const double remaining = static_cast<double>(length) - voice.position;
            if (voice.fadeOutRemaining == 0 && remaining <= static_cast<double>(fadeSamples) * voice.increment)
            {
                voice.fadeOutRemaining = fadeSamples;
                voice.fadeOutTotal = fadeSamples;
            }

            float env = 1.0f;
            if (voice.fadeInRemaining > 0)
            {
                env *= 1.0f - static_cast<float>(voice.fadeInRemaining) / static_cast<float>(fadeSamples);
                --voice.fadeInRemaining;
            }
            if (voice.fadeOutRemaining > 0)
            {
                env *= static_cast<float>(voice.fadeOutRemaining) / static_cast<float>(std::max(1, voice.fadeOutTotal));
                --voice.fadeOutRemaining;
                if (voice.fadeOutRemaining <= 0)
                {
                    voice.active = false;
                    continue;
                }
            }

            const float g = voice.gain * env * snap.outputGain;
            const float sL = readClip(clip, 0, voice.position, voice.reverse, slice.startSample, slice.endSample);
            const float sR = clip.numChannels() > 1
                                 ? readClip(clip, 1, voice.position, voice.reverse, slice.startSample, slice.endSample)
                                 : sL;
            outL += sL * g;
            outR += sR * g;
            voice.position += voice.increment;
        }

        left[i] = outL;
        if (right != nullptr)
            right[i] = outR;
    }

    (void) hostRate;
}

void LoopEngine::process(float* left, float* right, int numSamples, const HostTiming& timing)
{
    if (left == nullptr || numSamples <= 0)
        return;

    for (int i = 0; i < numSamples; ++i)
    {
        left[i] = 0.0f;
        if (right != nullptr)
            right[i] = 0.0f;
    }

    auto snap = snapshot;
    if (snap == nullptr || snap->steps.empty() || snap->slices.empty() || snap->clips.empty())
        return;

    const double hostRate = timing.sampleRate > 1.0 ? timing.sampleRate : sampleRate;
    const double bpm = timing.bpm > 1.0 ? timing.bpm : 120.0;
    const double ppqPerSample = (bpm / 60.0) / hostRate;
    const double length = loopLengthPpq(*snap);
    const bool playing = gate && (preview || timing.isPlaying);

    if (!playing)
    {
        lastTriggeredStep.store(-1);
        mixVoices(*snap, left, right, numSamples, hostRate);
        return;
    }

    double ppq = preview ? previewPpqPosition : timing.ppqPosition;
    if (!std::isfinite(ppq) || ppq < 0.0)
        ppq = 0.0;

    for (int i = 0; i < numSamples; ++i)
    {
        double loopPpq = std::fmod(ppq, length);
        if (loopPpq < 0.0)
            loopPpq += length;

        const double previousPpq = lastPpq.load();
        const bool jumped = previousPpq >= 0.0 && std::abs(ppq - previousPpq) > ppqPerSample * 4.0 + 0.0001;
        const int step = findStepAtPpq(*snap, loopPpq);
        if (step >= 0 && (step != lastTriggeredStep.load() || jumped || previousPpq < 0.0))
        {
            startVoice(*snap, snap->steps[static_cast<size_t>(step)], transpose, hostRate);
            lastTriggeredStep.store(step);
        }

        float tmpL = 0.0f;
        float tmpR = 0.0f;
        mixVoices(*snap, &tmpL, &tmpR, 1, hostRate);
        left[i] = tmpL;
        if (right != nullptr)
            right[i] = tmpR;

        lastPpq.store(ppq);
        ppq += ppqPerSample;
    }

    if (preview)
        previewPpqPosition = ppq;
}

void LoopEngine::advancePreviewClock(double bpm, double deltaSeconds)
{
    if (!preview)
        return;

    auto snap = snapshot;
    if (snap == nullptr || snap->steps.empty() || snap->slices.empty())
        return;

    const double length = loopLengthPpq(*snap);
    previewPpqPosition += (std::max(1.0, bpm) / 60.0) * std::max(0.0, deltaSeconds);
    double loopPpq = std::fmod(previewPpqPosition, length);
    if (loopPpq < 0.0)
        loopPpq += length;

    lastTriggeredStep.store(findStepAtPpq(*snap, loopPpq));
    lastPpq.store(previewPpqPosition);
}

std::vector<std::vector<float>> LoopEngine::renderLoop(double renderRate, double bpm) const
{
    auto snap = snapshot;
    std::vector<std::vector<float>> out(2);
    if (snap == nullptr)
        return out;

    renderRate = renderRate > 1.0 ? renderRate : 44100.0;
    bpm = bpm > 1.0 ? bpm : 120.0;
    const double seconds = (static_cast<double>(clampBars(snap->bars)) * 4.0) * 60.0 / bpm;
    const int numSamples = std::max(1, static_cast<int>(std::llround(seconds * renderRate)));
    out[0].assign(static_cast<size_t>(numSamples), 0.0f);
    out[1].assign(static_cast<size_t>(numSamples), 0.0f);

    LoopEngine renderer;
    renderer.prepare(renderRate, 512);
    renderer.setSnapshot(snap);
    renderer.setGate(true);
    renderer.setPreview(true);
    renderer.setTranspose(0);

    HostTiming timing;
    timing.sampleRate = renderRate;
    timing.bpm = bpm;
    timing.isPlaying = true;
    timing.numSamples = numSamples;
    renderer.process(out[0].data(), out[1].data(), numSamples, timing);
    return out;
}

} // namespace looplab
