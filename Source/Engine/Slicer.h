#pragma once

#include "Engine/Types.h"

#include <vector>

namespace looplab
{

struct SliceSettings
{
    SliceMode mode = SliceMode::Transient;
    int gridSlices = 16;
    float sensitivity = 0.55f; // 0 = few slices, 1 = many slices
    int maxSlices = kMaxSlices;
};

std::vector<float> mixToMono(const AudioClip& clip);

std::vector<Slice> sliceGrid(int sampleIndex, int numSamples, int gridSlices);

std::vector<Slice> sliceTransients(int sampleIndex,
                                   const AudioClip& clip,
                                   float sensitivity,
                                   int maxSlices = kMaxSlices);

std::vector<Slice> sliceClip(int sampleIndex, const AudioClip& clip, const SliceSettings& settings);

std::vector<Step> makeDefaultPattern(int numSlices, int bars);

} // namespace looplab
