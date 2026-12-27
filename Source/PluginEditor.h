#pragma once

#include "PluginProcessor.h"
#include "UI/ShadeLookAndFeel.h"
#include "UI/WaveformView.h"

class LoopshadeEditor : public juce::AudioProcessorEditor,
                        public juce::FileDragAndDropTarget,
                        public juce::DragAndDropContainer,
                        private juce::Timer
{
public:
    explicit LoopshadeEditor(LoopshadeProcessor&);
    ~LoopshadeEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

private:
    void timerCallback() override;
    void refreshFromModel();
    void configureKnob(juce::Slider& slider, juce::Label& label, const juce::String& text, double min, double max, double step);
    void styleSection(juce::Label& label, const juce::String& text);
    void loadClicked();
    void exportClicked();
    void dragExportClicked();
    void applySliceSettings();
    bool isAudioFile(const juce::String& path) const;
    void drawPanel(juce::Graphics& g, juce::Rectangle<int> bounds) const;

    LoopshadeProcessor& processor;
    ShadeLookAndFeel lookAndFeel;

    juce::Label logo, subtitle, bpmLabel, status, sliceReadout;
    juce::Label sliceHeader, variationHeader, editorHeader;
    juce::Label modeLabel, lengthLabel, sensitivityLabel, gridLabel;
    juce::ComboBox presetBox, sampleBox;
    juce::TextButton loadButton { "Load Sample" };
    juce::TextButton dragButton { "Drag WAV" };
    juce::TextButton saveButton { "Save WAV" };
    juce::TextButton previewButton { "Preview" };
    juce::TextButton resliceButton { "Reslice" };
    juce::TextButton generateButton { "Generate Variation" };
    juce::TextButton lockButton { "Lock" };
    juce::TextButton reverseButton { "Reverse" };
    juce::TextButton copySlotButton { "Copy" };
    juce::TextButton transientButton { "Transient" };
    juce::TextButton gridButton { "Grid" };
    juce::OwnedArray<juce::TextButton> lengthButtons;
    juce::OwnedArray<juce::TextButton> slotButtons;
    juce::ToggleButton alwaysPlay { "Always play" };

    juce::Slider sensitivity, gridSlices, outputGain, sliceGain, slicePitch;
    juce::Slider amount, ghost, shuffle, stutter, reverseAmt, pitchAmt, drop, swing, density;
    juce::Label amountL, ghostL, shuffleL, stutterL, reverseL, pitchL, dropL, swingL, densityL;
    juce::Label sliceGainL, slicePitchL, outputL;
    WaveformView waveform;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::Rectangle<int> headerBounds, slicePanel, wavePanel, variationPanel, editorPanel;
    juce::uint32 lastTickMs = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LoopshadeEditor)
};
