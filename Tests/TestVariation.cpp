#include "Engine/Slicer.h"
#include "Engine/Variation.h"

#include <cmath>
#include <string>

void check(bool condition, const std::string& message);

static bool sameSteps(const looplab::Variation& a, const looplab::Variation& b)
{
    if (a.steps.size() != b.steps.size())
        return false;
    for (size_t i = 0; i < a.steps.size(); ++i)
    {
        const auto& x = a.steps[i];
        const auto& y = b.steps[i];
        if (x.sliceIndex != y.sliceIndex || x.reverse != y.reverse || x.locked != y.locked)
            return false;
        if (std::abs(x.gain - y.gain) > 0.0001f || std::abs(x.pitchSemitones - y.pitchSemitones) > 0.0001f)
            return false;
    }
    return true;
}

void runVariationTests()
{
    using namespace looplab;

    Variation source;
    source.occupied = true;
    source.steps = makeDefaultPattern(8, 2);
    source.steps[3].locked = true;
    source.steps[3].sliceIndex = 7;
    source.steps[3].pitchSemitones = 5.0f;
    source.steps[3].gain = 0.8f;

    VariationParams quiet;
    quiet.amount = 0.0f;
    quiet.seed = 42;
    auto unchanged = generateVariation(source, quiet, 8);
    check(sameSteps(source, unchanged), "amount 0 leaves the loop unchanged");

    VariationParams busy;
    busy.amount = 1.0f;
    busy.shuffle = 1.0f;
    busy.stutter = 0.8f;
    busy.reverse = 0.8f;
    busy.pitch = 0.8f;
    busy.drop = 0.4f;
    busy.ghost = 0.5f;
    busy.density = 0.7f;
    busy.swing = 0.6f;
    busy.seed = 99;

    auto a = generateVariation(source, busy, 8);
    auto b = generateVariation(source, busy, 8);
    check(sameSteps(a, b), "same seed produces the same variation");
    check(a.steps[3].locked && a.steps[3].sliceIndex == 7 && a.steps[3].pitchSemitones == 5.0f,
          "locked steps stay unchanged");
    check(!sameSteps(source, a), "a strong variation changes unlocked steps");
    check(a.swing > 0.0f, "variation writes swing");

    busy.seed = 100;
    auto c = generateVariation(source, busy, 8);
    check(!sameSteps(a, c), "different seeds can produce different variations");

    Variation resized = source;
    resizePattern(resized, 4, 8);
    check(resized.steps.size() == 64, "resizePattern expands to 4 bars");
    check(resized.steps[3].locked, "resize keeps existing locked steps");

    std::vector<Slice> slices(8);
    slices[2].locked = true;
    Variation lockedSource;
    lockedSource.occupied = true;
    lockedSource.steps = makeDefaultPattern(8, 1);
    for (auto& step : lockedSource.steps)
    {
        if (step.sliceIndex == 2)
        {
            step.pitchSemitones = 3.0f;
            step.gain = 0.7f;
        }
    }
    applySliceLocks(lockedSource, slices);
    auto lockedOut = generateVariation(lockedSource, busy, 8);
    bool keptLockedSlice = true;
    for (size_t i = 0; i < lockedSource.steps.size(); ++i)
    {
        if (lockedSource.steps[i].sliceIndex != 2)
            continue;
        const auto& aStep = lockedSource.steps[i];
        const auto& bStep = lockedOut.steps[i];
        if (aStep.sliceIndex != bStep.sliceIndex || aStep.reverse != bStep.reverse
            || std::abs(aStep.gain - bStep.gain) > 0.0001f
            || std::abs(aStep.pitchSemitones - bStep.pitchSemitones) > 0.0001f)
            keptLockedSlice = false;
    }
    check(keptLockedSlice, "locked slices stay unchanged when generating a variation");
}
