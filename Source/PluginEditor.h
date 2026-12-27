#pragma once

#include "PluginProcessor.h"
#include "UI/LoopLabLookAndFeel.h"
#include "UI/WaveformView.h"

class LoopLabEditor : public juce::AudioProcessorEditor,
                      public juce::FileDragAndDropTarget,
                      public juce::DragAndDropContainer,
                      private juce::Timer
{
public:
    explicit LoopLabEditor(LoopLabProcessor&);
    ~LoopLabEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

private:
    void timerCallback() override;
    void refreshFromModel();
    void configureKnob(juce::Slider& slider, juce::Label& label, const juce::String& text);
    void loadClicked();
    void exportClicked();
    void dragExportClicked();
    bool isAudioFile(const juce::String& path) const;

    LoopLabProcessor& processor;
    LoopLabLookAndFeel lookAndFeel;

    juce::Label title, status, hostInfo, stepInfo;
    juce::TextButton loadButton { "Load samples" };
    juce::TextButton resliceButton { "Reslice" };
    juce::TextButton previewButton { "Preview" };
    juce::TextButton generateButton { "Generate variation" };
    juce::TextButton lockButton { "Lock step" };
    juce::TextButton exportButton { "Save WAV" };
    juce::TextButton dragButton { "Drag WAV" };
    juce::TextButton copySlotButton { "Copy to next slot" };
    juce::ToggleButton alwaysPlay { "Always play with transport" };
    juce::ComboBox sampleBox, sliceModeBox, barsBox;
    juce::Slider sensitivity, gridSlices, outputGain, stepGain, stepPitch;
    juce::ToggleButton reverseButton { "Reverse" };
    juce::Label sensitivityLabel, gridLabel, gainLabel, stepGainLabel, stepPitchLabel;
    juce::Slider amount, shuffle, stutter, reverseAmt, pitchAmt, drop, ghost, swing, density;
    juce::Label amountL, shuffleL, stutterL, reverseL, pitchL, dropL, ghostL, swingL, densityL;
    WaveformView waveform;
    juce::OwnedArray<juce::TextButton> slotButtons;
    juce::OwnedArray<juce::TextButton> stepButtons;
    std::unique_ptr<juce::FileChooser> chooser;
    int lastBars = -1;
    int lastSliceCount = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LoopLabEditor)
};
