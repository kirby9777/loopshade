#include "Engine/Variation.h"

#include <cmath>

namespace looplab
{
namespace
{
class Rng
{
public:
    explicit Rng(std::uint32_t seed) : state(seed == 0 ? 0xA341316Cu : seed) {}

    std::uint32_t next()
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    float nextFloat()
    {
        return static_cast<float>(next() >> 8) * (1.0f / 16777216.0f);
    }

    int nextInt(int n)
    {
        if (n <= 1)
            return 0;
        return static_cast<int>(next() % static_cast<std::uint32_t>(n));
    }

    bool chance(float p)
    {
        return nextFloat() < clampf(p, 0.0f, 1.0f);
    }

private:
    std::uint32_t state;
};

std::vector<int> unlockedIndices(const std::vector<Step>& steps)
{
    std::vector<int> idx;
    for (int i = 0; i < static_cast<int>(steps.size()); ++i)
        if (!steps[static_cast<size_t>(i)].locked)
            idx.push_back(i);
    return idx;
}
} // namespace

void resizePattern(Variation& variation, int bars, int numSlices)
{
    const int steps = stepsForBars(bars);
    auto& pattern = variation.steps;
    const int old = static_cast<int>(pattern.size());
    pattern.resize(static_cast<size_t>(steps));

    for (int i = old; i < steps; ++i)
    {
        auto& step = pattern[static_cast<size_t>(i)];
        if (numSlices > 0)
            step.sliceIndex = i % numSlices;
        else
            step.sliceIndex = -1;
        step.gain = 1.0f;
        step.pitchSemitones = 0.0f;
        step.reverse = false;
        step.locked = false;
    }

    if (numSlices > 0)
    {
        for (auto& step : pattern)
            if (step.sliceIndex >= numSlices)
                step.sliceIndex %= numSlices;
    }
    else
    {
        for (auto& step : pattern)
            step.sliceIndex = -1;
    }
}

void applySliceLocks(Variation& variation, const std::vector<Slice>& slices)
{
    for (auto& step : variation.steps)
    {
        if (step.sliceIndex >= 0 && step.sliceIndex < static_cast<int>(slices.size())
            && slices[static_cast<size_t>(step.sliceIndex)].locked)
            step.locked = true;
    }
}

Variation generateVariation(const Variation& source,
                            const VariationParams& params,
                            int numSlices)
{
    Variation out = source;
    out.occupied = true;
    if (out.name.empty())
        out.name = "Variation";

    const float amount = clampf(params.amount, 0.0f, 1.0f);
    if (amount <= 0.0001f || out.steps.empty() || numSlices <= 0)
        return out;

    Rng rng(params.seed);
    auto unlocked = unlockedIndices(out.steps);

    // Reorder unlocked hits by swapping pairs.
    const int shuffleSwaps = static_cast<int>(std::round(amount * clampf(params.shuffle, 0.0f, 1.0f)
                                                        * static_cast<float>(unlocked.size())));
    for (int s = 0; s < shuffleSwaps && unlocked.size() >= 2; ++s)
    {
        const int a = unlocked[static_cast<size_t>(rng.nextInt(static_cast<int>(unlocked.size())))];
        const int b = unlocked[static_cast<size_t>(rng.nextInt(static_cast<int>(unlocked.size())))];
        if (a == b)
            continue;
        std::swap(out.steps[static_cast<size_t>(a)].sliceIndex, out.steps[static_cast<size_t>(b)].sliceIndex);
        std::swap(out.steps[static_cast<size_t>(a)].gain, out.steps[static_cast<size_t>(b)].gain);
        std::swap(out.steps[static_cast<size_t>(a)].pitchSemitones, out.steps[static_cast<size_t>(b)].pitchSemitones);
        std::swap(out.steps[static_cast<size_t>(a)].reverse, out.steps[static_cast<size_t>(b)].reverse);
    }

    for (int i = 0; i < static_cast<int>(out.steps.size()); ++i)
    {
        auto& step = out.steps[static_cast<size_t>(i)];
        if (step.locked)
            continue;

        if (i > 0 && rng.chance(amount * params.stutter))
        {
            const auto& prev = out.steps[static_cast<size_t>(i - 1)];
            if (prev.sliceIndex >= 0)
            {
                step.sliceIndex = prev.sliceIndex;
                step.reverse = prev.reverse;
                step.pitchSemitones = prev.pitchSemitones;
            }
        }

        if (rng.chance(amount * params.reverse))
            step.reverse = !step.reverse;

        if (rng.chance(amount * params.pitch))
        {
            const float span = 1.0f + 11.0f * amount;
            step.pitchSemitones = (rng.nextFloat() * 2.0f - 1.0f) * span;
            step.pitchSemitones = std::round(step.pitchSemitones);
            step.pitchSemitones = clampf(step.pitchSemitones, -12.0f, 12.0f);
        }

        if (rng.chance(amount * params.drop))
        {
            step.sliceIndex = -1;
            step.gain = 1.0f;
        }
        else if (step.sliceIndex >= 0 && rng.chance(amount * params.ghost))
        {
            step.gain = 0.22f + 0.20f * rng.nextFloat();
        }
        else if (step.sliceIndex >= 0 && step.gain < 0.5f && rng.chance(0.35f * amount))
        {
            step.gain = 1.0f;
        }

        if (step.sliceIndex >= numSlices)
            step.sliceIndex = rng.nextInt(numSlices);
    }

    // Density: drop or refill unlocked steps toward the requested hit ratio.
    const float density = clampf(params.density, 0.0f, 1.0f);
    unlocked = unlockedIndices(out.steps);
    int active = 0;
    for (int idx : unlocked)
        if (out.steps[static_cast<size_t>(idx)].isActive())
            ++active;

    const int target = static_cast<int>(std::round(density * static_cast<float>(unlocked.size())));
    if (active > target)
    {
        int toDrop = active - target;
        for (int idx : unlocked)
        {
            if (toDrop <= 0)
                break;
            auto& step = out.steps[static_cast<size_t>(idx)];
            if (step.isActive() && rng.chance(0.35f + 0.65f * amount))
            {
                step.sliceIndex = -1;
                --toDrop;
            }
        }
    }
    else if (active < target)
    {
        int toFill = target - active;
        for (int idx : unlocked)
        {
            if (toFill <= 0)
                break;
            auto& step = out.steps[static_cast<size_t>(idx)];
            if (!step.isActive())
            {
                step.sliceIndex = rng.nextInt(numSlices);
                step.gain = rng.chance(params.ghost * amount) ? 0.3f : 1.0f;
                step.reverse = rng.chance(params.reverse * amount);
                --toFill;
            }
        }
    }

    out.swing = clampf(params.swing, 0.0f, 1.0f) * (0.35f + 0.65f * amount);
    return out;
}

} // namespace looplab
