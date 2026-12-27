#pragma once

#include "Engine/Types.h"
#include "Engine/Slicer.h"

#include <array>
#include <juce_data_structures/juce_data_structures.h>

namespace looplab
{

struct SampleSlot
{
    AudioClip clip;
    juce::String sourcePath;
};

struct ProjectModel
{
    std::vector<SampleSlot> samples;
    int activeSample = 0;
    SliceSettings sliceSettings;
    std::vector<Slice> slices;
    std::array<Variation, kNumSlots> slots {};
    int currentSlot = 0;
    int bars = 1;
    float outputGainDb = 0.0f;
    bool alwaysPlay = true;
    VariationParams variationParams;
    int selectedStep = 0;
    int selectedSlice = 0;
};

juce::ValueTree modelToValueTree(const ProjectModel& model);
bool modelFromValueTree(const juce::ValueTree& tree, ProjectModel& model, juce::String& error);

void ensureSlots(ProjectModel& model);
void rebuildDefaultLoop(ProjectModel& model);

} // namespace looplab
