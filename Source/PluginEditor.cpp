#include "PluginEditor.h"

namespace
{
const juce::StringArray kAudioExts { ".wav", ".aif", ".aiff", ".flac", ".mp3", ".ogg" };
}

LoopLabEditor::LoopLabEditor(LoopLabProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lookAndFeel);
    setSize(1080, 740);
    setResizable(true, true);
    setResizeLimits(920, 640, 1600, 1100);

    title.setText("LoopLab", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(26.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xfff2efe6));
    addAndMakeVisible(title);

    hostInfo.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(hostInfo);
    status.setColour(juce::Label::textColourId, juce::Colour(0xffc9c2b2));
    addAndMakeVisible(status);
    stepInfo.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(stepInfo);

    addAndMakeVisible(loadButton);
    addAndMakeVisible(resliceButton);
    addAndMakeVisible(previewButton);
    addAndMakeVisible(generateButton);
    addAndMakeVisible(lockButton);
    addAndMakeVisible(exportButton);
    addAndMakeVisible(dragButton);
    addAndMakeVisible(copySlotButton);
    addAndMakeVisible(alwaysPlay);
    addAndMakeVisible(reverseButton);
    addAndMakeVisible(waveform);
    addAndMakeVisible(sampleBox);
    addAndMakeVisible(sliceModeBox);
    addAndMakeVisible(barsBox);

    sliceModeBox.addItem("Transients", 1);
    sliceModeBox.addItem("Even grid", 2);
    barsBox.addItem("1 bar", 1);
    barsBox.addItem("2 bars", 2);
    barsBox.addItem("4 bars", 4);
    barsBox.addItem("8 bars", 8);

    auto setupLinear = [this](juce::Slider& s, juce::Label& label, const juce::String& text, double min, double max, double step)
    {
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 18);
        s.setRange(min, max, step);
        addAndMakeVisible(s);
        label.setText(text, juce::dontSendNotification);
        addAndMakeVisible(label);
    };

    setupLinear(sensitivity, sensitivityLabel, "Sensitivity", 0.0, 1.0, 0.01);
    setupLinear(gridSlices, gridLabel, "Grid slices", 2.0, 64.0, 1.0);
    setupLinear(outputGain, gainLabel, "Output dB", -24.0, 12.0, 0.1);
    setupLinear(stepGain, stepGainLabel, "Step volume", 0.0, 1.5, 0.01);
    setupLinear(stepPitch, stepPitchLabel, "Step pitch", -12.0, 12.0, 1.0);

    configureKnob(amount, amountL, "Amount");
    configureKnob(shuffle, shuffleL, "Shuffle");
    configureKnob(stutter, stutterL, "Stutter");
    configureKnob(reverseAmt, reverseL, "Reverse");
    configureKnob(pitchAmt, pitchL, "Pitch");
    configureKnob(drop, dropL, "Drop");
    configureKnob(ghost, ghostL, "Ghost");
    configureKnob(swing, swingL, "Swing");
    configureKnob(density, densityL, "Density");

    for (int i = 0; i < looplab::kNumSlots; ++i)
    {
        auto* b = slotButtons.add(new juce::TextButton(juce::String::charToString(static_cast<juce::juce_wchar>('A' + i))));
        b->setClickingTogglesState(false);
        b->onClick = [this, i] { processor.selectSlot(i); refreshFromModel(); };
        addAndMakeVisible(b);
    }

    loadButton.onClick = [this] { loadClicked(); };
    resliceButton.onClick = [this]
    {
        {
            const juce::ScopedLock lock(processor.getModelLock());
            auto& model = processor.getModel();
            model.sliceSettings.mode = sliceModeBox.getSelectedId() == 2 ? looplab::SliceMode::Grid
                                                                         : looplab::SliceMode::Transient;
            model.sliceSettings.sensitivity = static_cast<float>(sensitivity.getValue());
            model.sliceSettings.gridSlices = static_cast<int>(gridSlices.getValue());
        }
        processor.resliceActiveSample();
        refreshFromModel();
    };
    previewButton.onClick = [this]
    {
        processor.setPreview(!processor.isPreviewing());
        previewButton.setButtonText(processor.isPreviewing() ? "Stop preview" : "Preview");
    };
    generateButton.onClick = [this]
    {
        {
            const juce::ScopedLock lock(processor.getModelLock());
            auto& pms = processor.getModel().variationParams;
            pms.amount = static_cast<float>(amount.getValue());
            pms.shuffle = static_cast<float>(shuffle.getValue());
            pms.stutter = static_cast<float>(stutter.getValue());
            pms.reverse = static_cast<float>(reverseAmt.getValue());
            pms.pitch = static_cast<float>(pitchAmt.getValue());
            pms.drop = static_cast<float>(drop.getValue());
            pms.ghost = static_cast<float>(ghost.getValue());
            pms.swing = static_cast<float>(swing.getValue());
            pms.density = static_cast<float>(density.getValue());
        }
        processor.generateVariation();
        refreshFromModel();
    };
    lockButton.onClick = [this] { processor.toggleLockSelected(); refreshFromModel(); };
    exportButton.onClick = [this] { exportClicked(); };
    dragButton.onClick = [this] { dragExportClicked(); };
    copySlotButton.onClick = [this]
    {
        int next = 0;
        {
            const juce::ScopedLock lock(processor.getModelLock());
            next = (processor.getModel().currentSlot + 1) % looplab::kNumSlots;
        }
        processor.copyCurrentSlotTo(next);
        refreshFromModel();
    };
    alwaysPlay.onClick = [this] { processor.setAlwaysPlay(alwaysPlay.getToggleState()); };
    sampleBox.onChange = [this]
    {
        if (sampleBox.getSelectedItemIndex() >= 0)
            processor.selectSample(sampleBox.getSelectedItemIndex());
        refreshFromModel();
    };
    barsBox.onChange = [this]
    {
        processor.setBars(barsBox.getSelectedId());
        refreshFromModel();
    };
    outputGain.onValueChange = [this]
    {
        if (auto* param = processor.apvts.getParameter("gain"))
            param->setValueNotifyingHost(processor.apvts.getParameterRange("gain").convertTo0to1(static_cast<float>(outputGain.getValue())));
        processor.publishSnapshot();
    };
    auto pushStep = [this]
    {
        processor.updateSelectedStep(static_cast<float>(stepGain.getValue()),
                                     static_cast<float>(stepPitch.getValue()),
                                     reverseButton.getToggleState());
        refreshFromModel();
    };
    stepGain.onValueChange = pushStep;
    stepPitch.onValueChange = pushStep;
    reverseButton.onClick = pushStep;

    waveform.onSliceClicked = [this](int sliceIndex)
    {
        const juce::ScopedLock lock(processor.getModelLock());
        auto& model = processor.getModel();
        auto& steps = model.slots[static_cast<size_t>(model.currentSlot)].steps;
        for (int i = 0; i < static_cast<int>(steps.size()); ++i)
        {
            if (steps[static_cast<size_t>(i)].sliceIndex == sliceIndex)
            {
                model.selectedStep = i;
                break;
            }
        }
    };

    refreshFromModel();
    startTimerHz(20);
}

LoopLabEditor::~LoopLabEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void LoopLabEditor::configureKnob(juce::Slider& slider, juce::Label& label, const juce::String& text)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 54, 16);
    slider.setRange(0.0, 1.0, 0.01);
    addAndMakeVisible(slider);
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(label);
}

void LoopLabEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff14171c));
    g.setColour(juce::Colour(0xffe0a14a));
    g.fillRect(0, 0, getWidth(), 4);
}

void LoopLabEditor::resized()
{
    auto r = getLocalBounds().reduced(16);
    auto top = r.removeFromTop(36);
    title.setBounds(top.removeFromLeft(160));
    hostInfo.setBounds(top);

    auto toolbar = r.removeFromTop(32);
    loadButton.setBounds(toolbar.removeFromLeft(120));
    toolbar.removeFromLeft(8);
    sampleBox.setBounds(toolbar.removeFromLeft(180));
    toolbar.removeFromLeft(8);
    sliceModeBox.setBounds(toolbar.removeFromLeft(120));
    toolbar.removeFromLeft(8);
    resliceButton.setBounds(toolbar.removeFromLeft(90));
    toolbar.removeFromLeft(8);
    barsBox.setBounds(toolbar.removeFromLeft(100));
    toolbar.removeFromLeft(8);
    previewButton.setBounds(toolbar.removeFromLeft(120));
    toolbar.removeFromLeft(8);
    alwaysPlay.setBounds(toolbar);

    r.removeFromTop(8);
    auto sliceRow = r.removeFromTop(28);
    sensitivityLabel.setBounds(sliceRow.removeFromLeft(90));
    sensitivity.setBounds(sliceRow.removeFromLeft(220));
    sliceRow.removeFromLeft(12);
    gridLabel.setBounds(sliceRow.removeFromLeft(80));
    gridSlices.setBounds(sliceRow.removeFromLeft(220));

    r.removeFromTop(8);
    waveform.setBounds(r.removeFromTop(150));
    r.removeFromTop(10);

    auto slots = r.removeFromTop(32);
    generateButton.setBounds(slots.removeFromLeft(160));
    slots.removeFromLeft(8);
    copySlotButton.setBounds(slots.removeFromLeft(150));
    slots.removeFromLeft(12);
    for (auto* b : slotButtons)
    {
        b->setBounds(slots.removeFromLeft(36));
        slots.removeFromLeft(4);
    }

    r.removeFromTop(8);
    auto knobs = r.removeFromTop(108);
    juce::Slider* knobList[] = { &amount, &shuffle, &stutter, &reverseAmt, &pitchAmt, &drop, &ghost, &swing, &density };
    juce::Label* knobLabels[] = { &amountL, &shuffleL, &stutterL, &reverseL, &pitchL, &dropL, &ghostL, &swingL, &densityL };
    const int knobW = knobs.getWidth() / 9;
    for (int i = 0; i < 9; ++i)
    {
        auto cell = knobs.removeFromLeft(knobW);
        knobLabels[i]->setBounds(cell.removeFromTop(16));
        knobList[i]->setBounds(cell);
    }

    r.removeFromTop(8);
    const int bars = lastBars > 0 ? lastBars : 1;
    const int rows = bars;
    auto grid = r.removeFromTop(rows * 30);
    const int stepW = std::max(18, grid.getWidth() / 16);
    for (int i = 0; i < stepButtons.size(); ++i)
    {
        const int row = i / 16;
        const int col = i % 16;
        stepButtons[i]->setBounds(grid.getX() + col * stepW, grid.getY() + row * 30, stepW - 3, 26);
    }

    r.removeFromTop(8);
    auto edit = r.removeFromTop(28);
    lockButton.setBounds(edit.removeFromLeft(100));
    edit.removeFromLeft(8);
    reverseButton.setBounds(edit.removeFromLeft(90));
    edit.removeFromLeft(8);
    stepGainLabel.setBounds(edit.removeFromLeft(90));
    stepGain.setBounds(edit.removeFromLeft(180));
    edit.removeFromLeft(8);
    stepPitchLabel.setBounds(edit.removeFromLeft(80));
    stepPitch.setBounds(edit.removeFromLeft(180));
    stepInfo.setBounds(edit);

    r.removeFromTop(8);
    auto bottom = r.removeFromTop(32);
    gainLabel.setBounds(bottom.removeFromLeft(80));
    outputGain.setBounds(bottom.removeFromLeft(220));
    bottom.removeFromLeft(12);
    exportButton.setBounds(bottom.removeFromLeft(110));
    bottom.removeFromLeft(8);
    dragButton.setBounds(bottom.removeFromLeft(110));

    r.removeFromTop(6);
    status.setBounds(r.removeFromTop(24));
}

void LoopLabEditor::timerCallback()
{
    refreshFromModel();
}

void LoopLabEditor::refreshFromModel()
{
    looplab::ProjectModel copy;
    {
        const juce::ScopedLock lock(processor.getModelLock());
        copy = processor.getModel();
    }

    if (sampleBox.getNumItems() != static_cast<int>(copy.samples.size()))
    {
        sampleBox.clear(juce::dontSendNotification);
        for (int i = 0; i < static_cast<int>(copy.samples.size()); ++i)
            sampleBox.addItem(copy.samples[static_cast<size_t>(i)].clip.name, i + 1);
    }
    if (!copy.samples.empty())
        sampleBox.setSelectedItemIndex(copy.activeSample, juce::dontSendNotification);

    sliceModeBox.setSelectedId(copy.sliceSettings.mode == looplab::SliceMode::Grid ? 2 : 1, juce::dontSendNotification);
    if (!sensitivity.isMouseButtonDown())
        sensitivity.setValue(copy.sliceSettings.sensitivity, juce::dontSendNotification);
    if (!gridSlices.isMouseButtonDown())
        gridSlices.setValue(copy.sliceSettings.gridSlices, juce::dontSendNotification);
    barsBox.setSelectedId(copy.bars, juce::dontSendNotification);
    alwaysPlay.setToggleState(copy.alwaysPlay, juce::dontSendNotification);
    if (!outputGain.isMouseButtonDown())
        outputGain.setValue(copy.outputGainDb, juce::dontSendNotification);
    auto setKnob = [](juce::Slider& slider, float value)
    {
        if (!slider.isMouseButtonDown())
            slider.setValue(value, juce::dontSendNotification);
    };
    setKnob(amount, copy.variationParams.amount);
    setKnob(shuffle, copy.variationParams.shuffle);
    setKnob(stutter, copy.variationParams.stutter);
    setKnob(reverseAmt, copy.variationParams.reverse);
    setKnob(pitchAmt, copy.variationParams.pitch);
    setKnob(drop, copy.variationParams.drop);
    setKnob(ghost, copy.variationParams.ghost);
    setKnob(swing, copy.variationParams.swing);
    setKnob(density, copy.variationParams.density);

    for (int i = 0; i < slotButtons.size(); ++i)
        slotButtons[i]->setToggleState(i == copy.currentSlot, juce::dontSendNotification);

    const int needed = looplab::stepsForBars(copy.bars);
    if (stepButtons.size() != needed || lastBars != copy.bars)
    {
        stepButtons.clear();
        for (int i = 0; i < needed; ++i)
        {
            auto* b = stepButtons.add(new juce::TextButton(juce::String(i + 1)));
            b->onClick = [this, i]
            {
                processor.setSelectedStep(i);
                refreshFromModel();
            };
            addAndMakeVisible(b);
        }
        lastBars = copy.bars;
        resized();
    }

    const auto& steps = copy.slots[static_cast<size_t>(copy.currentSlot)].steps;
    for (int i = 0; i < stepButtons.size(); ++i)
    {
        juce::String text = "-";
        bool locked = false;
        bool active = false;
        if (i < static_cast<int>(steps.size()))
        {
            const auto& step = steps[static_cast<size_t>(i)];
            locked = step.locked;
            active = step.isActive();
            if (step.sliceIndex >= 0)
                text = juce::String(step.sliceIndex + 1);
            if (step.reverse)
                text += "r";
            if (locked)
                text += "*";
        }
        const bool playing = (processor.getHostIsPlaying() || processor.isPreviewing())
                             && i == processor.getCurrentStep();
        stepButtons[i]->setButtonText(text);
        stepButtons[i]->setToggleState(i == copy.selectedStep, juce::dontSendNotification);
        auto colour = locked ? juce::Colour(0xff2f6a45)
                             : (active ? juce::Colour(0xff2a313c) : juce::Colour(0xff1b2028));
        if (playing)
            colour = juce::Colour(0xff3d6f9c);
        stepButtons[i]->setColour(juce::TextButton::buttonColourId, colour);
    }

    if (copy.selectedStep >= 0 && copy.selectedStep < static_cast<int>(steps.size()))
    {
        const auto& step = steps[static_cast<size_t>(copy.selectedStep)];
        if (!stepGain.isMouseButtonDown())
            stepGain.setValue(step.gain, juce::dontSendNotification);
        if (!stepPitch.isMouseButtonDown())
            stepPitch.setValue(step.pitchSemitones, juce::dontSendNotification);
        reverseButton.setToggleState(step.reverse, juce::dontSendNotification);
        lockButton.setButtonText(step.locked ? "Unlock step" : "Lock step");
        stepInfo.setText("Step " + juce::String(copy.selectedStep + 1)
                             + (step.sliceIndex >= 0 ? "  slice " + juce::String(step.sliceIndex + 1) : "  empty"),
                         juce::dontSendNotification);
    }

    const looplab::AudioClip* clip = nullptr;
    if (!copy.samples.empty())
        clip = &copy.samples[static_cast<size_t>(copy.activeSample)].clip;
    const int playhead = (processor.getHostIsPlaying() || processor.isPreviewing())
                             ? processor.getPlayheadSample()
                             : -1;
    waveform.setClip(clip, copy.slices, playhead);

    hostInfo.setText(juce::String(processor.getHostBpm(), 1) + " BPM   "
                         + (processor.getHostIsPlaying() ? "Host playing" : "Host stopped")
                         + (processor.isPreviewing() ? "   Preview" : ""),
                     juce::dontSendNotification);
    status.setText(processor.getStatus(), juce::dontSendNotification);
    previewButton.setButtonText(processor.isPreviewing() ? "Stop preview" : "Preview");
}

bool LoopLabEditor::isAudioFile(const juce::String& path) const
{
    return kAudioExts.contains(juce::File(path).getFileExtension().toLowerCase());
}

bool LoopLabEditor::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& f : files)
        if (isAudioFile(f))
            return true;
    return false;
}

void LoopLabEditor::filesDropped(const juce::StringArray& files, int, int)
{
    juce::StringArray audio;
    for (const auto& f : files)
        if (isAudioFile(f))
            audio.add(f);
    processor.loadSampleFiles(audio);
    refreshFromModel();
}

void LoopLabEditor::loadClicked()
{
    chooser = std::make_unique<juce::FileChooser>("Load samples",
                                                  juce::File{},
                                                  "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
    constexpr auto chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::canSelectMultipleItems;
    chooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        juce::StringArray paths;
        for (const auto& file : fc.getResults())
            paths.add(file.getFullPathName());
        if (!paths.isEmpty())
            processor.loadSampleFiles(paths);
        refreshFromModel();
    });
}

void LoopLabEditor::exportClicked()
{
    chooser = std::make_unique<juce::FileChooser>("Save loop as WAV",
                                                  juce::File::getSpecialLocation(juce::File::userMusicDirectory)
                                                      .getChildFile("LoopLab-loop.wav"),
                                                  "*.wav");
    constexpr auto chooserFlags = juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting;
    chooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file == juce::File{})
            return;
        if (!file.hasFileExtension(".wav"))
            file = file.withFileExtension(".wav");
        processor.exportLoop(file);
        refreshFromModel();
    });
}

void LoopLabEditor::dragExportClicked()
{
    auto file = processor.writeTempLoopWav();
    if (file.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false);
    refreshFromModel();
}
