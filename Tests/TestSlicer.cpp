#include "Engine/Slicer.h"

#include <cmath>
#include <string>

void check(bool condition, const std::string& message);

void runSlicerTests()
{
    using namespace looplab;

    auto grid = sliceGrid(0, 8000, 8);
    check(grid.size() == 8, "grid slice count");
    check(grid.front().startSample == 0, "grid starts at 0");
    check(grid.back().endSample == 8000, "grid ends at sample length");
    for (size_t i = 1; i < grid.size(); ++i)
        check(grid[i].startSample == grid[i - 1].endSample, "grid slices are contiguous");

    AudioClip clip;
    clip.sampleRate = 44100.0;
    clip.channels = { std::vector<float>(44100, 0.0f) };
    auto addClick = [&](int pos)
    {
        for (int i = 0; i < 64 && pos + i < 44100; ++i)
            clip.channels[0][static_cast<size_t>(pos + i)] = (i == 0 ? 1.0f : 0.2f);
    };
    addClick(2000);
    addClick(12000);
    addClick(24000);
    addClick(36000);

    auto transients = sliceTransients(0, clip, 0.7f, 64);
    check(transients.size() >= 4, "transient detection finds several hits, got " + std::to_string(transients.size()));
    check(transients.front().startSample == 0, "transient slices start at 0");
    check(transients.back().endSample == 44100, "transient slices cover the sample");

    auto pattern = makeDefaultPattern(4, 1);
    check(pattern.size() == 16, "1 bar has 16 steps");
    check(pattern[0].sliceIndex == 0 && pattern[5].sliceIndex == 1, "default pattern cycles slices");
    check(makeDefaultPattern(4, 8).size() == 128, "8 bars have 128 steps");
}
