#pragma once

#include "Engine/Types.h"
#include "UI/ShadeLookAndFeel.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

class WaveformView : public juce::Component
{
public:
    void setLookAndFeelRef(ShadeLookAndFeel* laf) { lookAndFeel = laf; }
    void setClip(const looplab::AudioClip* clip,
                 const std::vector<looplab::Slice>& slices,
                 const std::vector<bool>& reversed,
                 int selectedSlice,
                 int playheadSample);

    std::function<void(int sliceIndex)> onSliceClicked;
    std::function<void(int sliceIndex)> onPadlockClicked;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;

private:
    juce::Rectangle<float> sliceBounds(int index) const;
    juce::Rectangle<float> padlockBounds(int index) const;
    int sliceAt(juce::Point<float> pos) const;
    void drawPadlock(juce::Graphics& g, juce::Rectangle<float> bounds, bool locked) const;

    ShadeLookAndFeel* lookAndFeel = nullptr;
    looplab::AudioClip clip;
    std::vector<looplab::Slice> slices;
    std::vector<bool> reversed;
    int selectedSlice = -1;
    int playheadSample = -1;
    bool hasClip = false;
};
