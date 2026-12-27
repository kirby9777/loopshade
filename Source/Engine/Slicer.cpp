#include "Engine/Slicer.h"

#include <cmath>
#include <numeric>

namespace looplab
{
namespace
{
float percentile(std::vector<float> values, float p)
{
    if (values.empty())
        return 0.0f;

    p = clampf(p, 0.0f, 1.0f);
    const auto idx = static_cast<size_t>(p * static_cast<float>(values.size() - 1));
    std::nth_element(values.begin(), values.begin() + static_cast<std::ptrdiff_t>(idx), values.end());
    return values[idx];
}
} // namespace

std::vector<float> mixToMono(const AudioClip& clip)
{
    const int n = clip.numSamples();
    std::vector<float> mono(static_cast<size_t>(std::max(0, n)), 0.0f);
    if (n <= 0 || clip.channels.empty())
        return mono;

    const float scale = 1.0f / static_cast<float>(clip.numChannels());
    for (int i = 0; i < n; ++i)
    {
        float sum = 0.0f;
        for (const auto& ch : clip.channels)
            sum += (i < static_cast<int>(ch.size()) ? ch[static_cast<size_t>(i)] : 0.0f);
        mono[static_cast<size_t>(i)] = sum * scale;
    }
    return mono;
}

std::vector<Slice> sliceGrid(int sampleIndex, int numSamples, int gridSlices)
{
    std::vector<Slice> slices;
    if (numSamples <= 0)
        return slices;

    gridSlices = std::max(1, std::min(gridSlices, kMaxSlices));
    gridSlices = std::min(gridSlices, numSamples);

    slices.reserve(static_cast<size_t>(gridSlices));
    for (int i = 0; i < gridSlices; ++i)
    {
        Slice s;
        s.sampleIndex = sampleIndex;
        s.startSample = static_cast<int>((static_cast<long long>(i) * numSamples) / gridSlices);
        s.endSample = static_cast<int>((static_cast<long long>(i + 1) * numSamples) / gridSlices);
        if (s.endSample <= s.startSample)
            s.endSample = std::min(numSamples, s.startSample + 1);
        slices.push_back(s);
    }
    return slices;
}

std::vector<Slice> sliceTransients(int sampleIndex,
                                   const AudioClip& clip,
                                   float sensitivity,
                                   int maxSlices)
{
    const int n = clip.numSamples();
    if (n <= 0)
        return {};

    const auto mono = mixToMono(clip);
    const double sr = clip.sampleRate > 1.0 ? clip.sampleRate : 44100.0;
    const int hop = std::max(32, static_cast<int>(sr * 0.005));          // 5 ms
    const int window = std::max(hop * 2, static_cast<int>(sr * 0.020));  // 20 ms
    const int minDistance = std::max(1, static_cast<int>(sr * 0.040));   // 40 ms
    maxSlices = std::max(1, std::min(maxSlices, kMaxSlices));
    sensitivity = clampf(sensitivity, 0.0f, 1.0f);

    std::vector<float> energy;
    for (int pos = 0; pos < n; pos += hop)
    {
        const int end = std::min(n, pos + window);
        double sum = 0.0;
        for (int i = pos; i < end; ++i)
        {
            const float v = mono[static_cast<size_t>(i)];
            sum += static_cast<double>(v) * static_cast<double>(v);
        }
        const int count = std::max(1, end - pos);
        energy.push_back(static_cast<float>(std::sqrt(sum / static_cast<double>(count))));
    }

    std::vector<float> onset(energy.size(), 0.0f);
    for (size_t i = 1; i < energy.size(); ++i)
        onset[i] = std::max(0.0f, energy[i] - energy[i - 1]);

    const float noise = percentile(onset, 0.50f);
    const float peak = percentile(onset, 0.95f);
    const float thresh = noise + (1.0f - sensitivity) * std::max(0.0001f, peak - noise) * 0.85f
                         + (1.0f - sensitivity) * 0.002f;

    std::vector<int> cuts;
    cuts.push_back(0);

    int lastCut = 0;
    for (size_t i = 1; i + 1 < onset.size(); ++i)
    {
        if (onset[i] < thresh)
            continue;
        if (onset[i] < onset[i - 1] || onset[i] < onset[i + 1])
            continue;

        const int samplePos = static_cast<int>(i) * hop;
        if (samplePos - lastCut < minDistance)
            continue;
        if (samplePos <= 0 || samplePos >= n - minDistance / 2)
            continue;

        cuts.push_back(samplePos);
        lastCut = samplePos;
        if (static_cast<int>(cuts.size()) >= maxSlices)
            break;
    }

    if (cuts.size() == 1)
        return sliceGrid(sampleIndex, n, std::min(8, std::max(1, n / std::max(1, minDistance))));

    std::vector<Slice> slices;
    slices.reserve(cuts.size());
    for (size_t i = 0; i < cuts.size(); ++i)
    {
        Slice s;
        s.sampleIndex = sampleIndex;
        s.startSample = cuts[i];
        s.endSample = (i + 1 < cuts.size()) ? cuts[i + 1] : n;
        if (s.endSample > s.startSample)
            slices.push_back(s);
    }
    return slices;
}

std::vector<Slice> sliceClip(int sampleIndex, const AudioClip& clip, const SliceSettings& settings)
{
    if (settings.mode == SliceMode::Grid)
        return sliceGrid(sampleIndex, clip.numSamples(), settings.gridSlices);

    return sliceTransients(sampleIndex, clip, settings.sensitivity, settings.maxSlices);
}

std::vector<Step> makeDefaultPattern(int numSlices, int bars)
{
    const int steps = stepsForBars(bars);
    std::vector<Step> pattern(static_cast<size_t>(steps));
    if (numSlices <= 0)
        return pattern;

    for (int i = 0; i < steps; ++i)
    {
        pattern[static_cast<size_t>(i)].sliceIndex = i % numSlices;
        pattern[static_cast<size_t>(i)].gain = 1.0f;
    }
    return pattern;
}

} // namespace looplab
