#pragma once

#include "Engine/Types.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

class WaveformView : public juce::Component
{
public:
    void setClip(const looplab::AudioClip* clip, const std::vector<looplab::Slice>& slices, int playheadSample);
    std::function<void(int sliceIndex)> onSliceClicked;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;

private:
    looplab::AudioClip clip;
    std::vector<looplab::Slice> slices;
    int playheadSample = -1;
    bool hasClip = false;
};
