#include "PluginEditor.h"

namespace
{
const juce::StringArray kAudioExts { ".wav", ".aif", ".aiff", ".flac", ".mp3", ".ogg" };
constexpr int kBars[] = { 1, 2, 4, 8 };
}

LoopshadeEditor::LoopshadeEditor(LoopshadeProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lookAndFeel);
    setSize(1152, 864);
    setResizable(true, true);
    setResizeLimits(960, 720, 1536, 1152);
    if (auto* boundsConstrainer = getConstrainer())
        boundsConstrainer->setFixedAspectRatio(1152.0 / 864.0);

    logo.setText("LOOPSHADE", juce::dontSendNotification);
    logo.getProperties().set("logo", true);
    logo.setFont(lookAndFeel.logoFont(40.0f));
    logo.setColour(juce::Label::textColourId, shade::textPrimary());
    logo.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(logo);

    subtitle.setText("LOOP VARIATION ENGINE", juce::dontSendNotification);
    subtitle.setFont(lookAndFeel.uiFont(13.0f).withExtraKerningFactor(0.18f));
    subtitle.setColour(juce::Label::textColourId, shade::textSecondary());
    addAndMakeVisible(subtitle);

    bpmLabel.getProperties().set("mono", true);
    bpmLabel.setFont(lookAndFeel.monoFont(13.0f));
    bpmLabel.setJustificationType(juce::Justification::centred);
    bpmLabel.setColour(juce::Label::textColourId, shade::textPrimary());
    bpmLabel.setColour(juce::Label::backgroundColourId, shade::panelRaised());
    bpmLabel.setColour(juce::Label::outlineColourId, shade::border());
    addAndMakeVisible(bpmLabel);

    status.setColour(juce::Label::textColourId, shade::textMuted());
    status.setFont(lookAndFeel.uiFont(12.0f));
    addAndMakeVisible(status);

    styleSection(sliceHeader, "SLICE");
    styleSection(variationHeader, "VARIATION");
    styleSection(editorHeader, "SLICE EDITOR");

    modeLabel.setText("MODE", juce::dontSendNotification);
    modeLabel.setColour(juce::Label::textColourId, shade::textSecondary());
    addAndMakeVisible(modeLabel);
    lengthLabel.setText("LOOP LENGTH", juce::dontSendNotification);
    lengthLabel.setColour(juce::Label::textColourId, shade::textSecondary());
    addAndMakeVisible(lengthLabel);
    sensitivityLabel.setText("Sensitivity", juce::dontSendNotification);
    addAndMakeVisible(sensitivityLabel);
    gridLabel.setText("Grid slices", juce::dontSendNotification);
    addAndMakeVisible(gridLabel);

    sliceReadout.getProperties().set("mono", true);
    sliceReadout.setFont(lookAndFeel.monoFont(12.0f));
    sliceReadout.setColour(juce::Label::textColourId, shade::textPrimary());
    addAndMakeVisible(sliceReadout);

    presetBox.addItem("Init", 1);
    for (int i = 0; i < looplab::kNumSlots; ++i)
        presetBox.addItem("Slot " + juce::String::charToString(static_cast<juce::juce_wchar>('A' + i)), i + 2);
    presetBox.setSelectedId(2, juce::dontSendNotification);
    addAndMakeVisible(presetBox);
    addAndMakeVisible(sampleBox);

    addAndMakeVisible(loadButton);
    addAndMakeVisible(dragButton);
    addAndMakeVisible(saveButton);
    addAndMakeVisible(previewButton);
    addAndMakeVisible(resliceButton);
    addAndMakeVisible(generateButton);
    addAndMakeVisible(lockButton);
    addAndMakeVisible(reverseButton);
    addAndMakeVisible(copySlotButton);
    addAndMakeVisible(alwaysPlay);
    addAndMakeVisible(transientButton);
    addAndMakeVisible(gridButton);
    addAndMakeVisible(waveform);
    waveform.setLookAndFeelRef(&lookAndFeel);

    transientButton.setClickingTogglesState(true);
    gridButton.setClickingTogglesState(true);
    reverseButton.setClickingTogglesState(true);
    lockButton.setClickingTogglesState(true);

    for (int bars : kBars)
    {
        auto* b = lengthButtons.add(new juce::TextButton(juce::String(bars) + (bars == 1 ? " Bar" : " Bars")));
        b->setClickingTogglesState(true);
        b->onClick = [this, bars]
        {
            processor.setBars(bars);
            refreshFromModel();
        };
        addAndMakeVisible(b);
    }

    auto setupLinear = [this](juce::Slider& s, double min, double max, double step)
    {
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 48, 18);
        s.setRange(min, max, step);
        addAndMakeVisible(s);
    };
    setupLinear(sensitivity, 0.0, 1.0, 0.01);
    setupLinear(gridSlices, 2.0, 64.0, 1.0);

    configureKnob(outputGain, outputL, "Output", -24.0, 12.0, 0.1);
    configureKnob(sliceGain, sliceGainL, "Slice Vol", 0.0, 1.5, 0.01);
    configureKnob(slicePitch, slicePitchL, "Slice Pitch", -12.0, 12.0, 1.0);
    configureKnob(amount, amountL, "Amount", 0.0, 1.0, 0.01);
    configureKnob(ghost, ghostL, "Ghost", 0.0, 1.0, 0.01);
    configureKnob(shuffle, shuffleL, "Shuffle", 0.0, 1.0, 0.01);
    configureKnob(stutter, stutterL, "Stutter", 0.0, 1.0, 0.01);
    configureKnob(reverseAmt, reverseL, "Reverse", 0.0, 1.0, 0.01);
    configureKnob(pitchAmt, pitchL, "Pitch", 0.0, 1.0, 0.01);
    configureKnob(drop, dropL, "Drop", 0.0, 1.0, 0.01);
    configureKnob(swing, swingL, "Swing", 0.0, 1.0, 0.01);
    configureKnob(density, densityL, "Density", 0.0, 1.0, 0.01);

    for (int i = 0; i < looplab::kNumSlots; ++i)
    {
        auto* b = slotButtons.add(new juce::TextButton(juce::String::charToString(static_cast<juce::juce_wchar>('A' + i))));
        b->setClickingTogglesState(true);
        b->onClick = [this, i]
        {
            processor.selectSlot(i);
            refreshFromModel();
        };
        addAndMakeVisible(b);
    }

    loadButton.onClick = [this] { loadClicked(); };
    dragButton.onClick = [this] { dragExportClicked(); };
    saveButton.onClick = [this] { exportClicked(); };
    previewButton.onClick = [this]
    {
        processor.setPreview(!processor.isPreviewing());
        refreshFromModel();
    };
    resliceButton.onClick = [this]
    {
        applySliceSettings();
        processor.resliceActiveSample();
        refreshFromModel();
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
    lockButton.onClick = [this]
    {
        processor.toggleLockSelected();
        refreshFromModel();
    };
    reverseButton.onClick = [this]
    {
        processor.updateSelectedSlice(static_cast<float>(sliceGain.getValue()),
                                      static_cast<float>(slicePitch.getValue()),
                                      reverseButton.getToggleState());
        refreshFromModel();
    };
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
    transientButton.onClick = [this]
    {
        transientButton.setToggleState(true, juce::dontSendNotification);
        gridButton.setToggleState(false, juce::dontSendNotification);
        applySliceSettings();
        processor.resliceActiveSample();
        refreshFromModel();
    };
    gridButton.onClick = [this]
    {
        gridButton.setToggleState(true, juce::dontSendNotification);
        transientButton.setToggleState(false, juce::dontSendNotification);
        applySliceSettings();
        processor.resliceActiveSample();
        refreshFromModel();
    };
    sampleBox.onChange = [this]
    {
        if (sampleBox.getSelectedItemIndex() >= 0)
            processor.selectSample(sampleBox.getSelectedItemIndex());
        refreshFromModel();
    };
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id == 1)
            processor.resetCurrentSlot();
        else if (id >= 2)
            processor.selectSlot(id - 2);
        refreshFromModel();
    };
    sensitivity.onValueChange = [this] { applySliceSettings(); };
    gridSlices.onValueChange = [this] { applySliceSettings(); };
    outputGain.onValueChange = [this]
    {
        if (auto* param = processor.apvts.getParameter("gain"))
            param->setValueNotifyingHost(processor.apvts.getParameterRange("gain").convertTo0to1(static_cast<float>(outputGain.getValue())));
        processor.publishSnapshot();
    };
    auto pushSlice = [this]
    {
        processor.updateSelectedSlice(static_cast<float>(sliceGain.getValue()),
                                      static_cast<float>(slicePitch.getValue()),
                                      reverseButton.getToggleState());
        refreshFromModel();
    };
    sliceGain.onValueChange = pushSlice;
    slicePitch.onValueChange = pushSlice;

    waveform.onSliceClicked = [this](int sliceIndex)
    {
        processor.setSelectedSlice(sliceIndex);
        refreshFromModel();
    };
    waveform.onPadlockClicked = [this](int sliceIndex)
    {
        processor.toggleLockSlice(sliceIndex);
        refreshFromModel();
    };

    lastTickMs = juce::Time::getMillisecondCounter();
    refreshFromModel();
    resized();
    startTimerHz(30);
}

LoopshadeEditor::~LoopshadeEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void LoopshadeEditor::styleSection(juce::Label& label, const juce::String& text)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(lookAndFeel.uiFont(14.0f, true));
    label.setColour(juce::Label::textColourId, shade::accent());
    addAndMakeVisible(label);
}

void LoopshadeEditor::configureKnob(juce::Slider& slider, juce::Label& label, const juce::String& text,
                                    double min, double max, double step)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRange(min, max, step);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f,
                               juce::MathConstants<float>::pi * 2.8f, true);
    addAndMakeVisible(slider);
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, shade::textSecondary());
    addAndMakeVisible(label);
}

void LoopshadeEditor::drawPanel(juce::Graphics& g, juce::Rectangle<int> bounds) const
{
    g.setColour(shade::panel());
    g.fillRoundedRectangle(bounds.toFloat(), 10.0f);
    g.setColour(shade::border());
    g.drawRoundedRectangle(bounds.toFloat().reduced(0.5f), 10.0f, 1.0f);
}

void LoopshadeEditor::paint(juce::Graphics& g)
{
    g.fillAll(shade::background());
    juce::ColourGradient haze(shade::accent().withAlpha(0.07f), 0.0f, 0.0f,
                              shade::background(), static_cast<float>(getWidth()), static_cast<float>(getHeight()), false);
    g.setGradientFill(haze);
    g.fillRect(getLocalBounds());

    g.setColour(shade::panel());
    g.fillRect(headerBounds);
    g.setColour(shade::border());
    g.drawLine(0.0f, static_cast<float>(headerBounds.getBottom()), static_cast<float>(getWidth()),
               static_cast<float>(headerBounds.getBottom()), 1.0f);

    drawPanel(g, slicePanel);
    drawPanel(g, wavePanel);
    drawPanel(g, variationPanel);
    drawPanel(g, editorPanel);
}

void LoopshadeEditor::resized()
{
    auto bounds = getLocalBounds();
    headerBounds = bounds.removeFromTop(88);
    auto header = headerBounds.reduced(16, 12);
    auto logoArea = header.removeFromLeft(280);
    logo.setBounds(logoArea.removeFromTop(46));
    subtitle.setBounds(logoArea);

    dragButton.setBounds(header.removeFromRight(108).withSizeKeepingCentre(108, 36));
    header.removeFromRight(8);
    loadButton.setBounds(header.removeFromRight(120).withSizeKeepingCentre(120, 36));
    header.removeFromRight(8);
    bpmLabel.setBounds(header.removeFromRight(92).withSizeKeepingCentre(92, 36));
    header.removeFromRight(8);
    presetBox.setBounds(header.removeFromRight(120).withSizeKeepingCentre(120, 36));

    auto body = bounds.reduced(16);
    editorPanel = body.removeFromBottom(132);
    body.removeFromBottom(10);
    slicePanel = body.removeFromLeft(188);
    body.removeFromLeft(10);
    variationPanel = body.removeFromRight(228);
    body.removeFromRight(10);
    wavePanel = body;

    auto slice = slicePanel.reduced(12);
    status.setBounds(slice.removeFromBottom(32));
    slice.removeFromBottom(6);
    sliceHeader.setBounds(slice.removeFromTop(20));
    slice.removeFromTop(6);
    modeLabel.setBounds(slice.removeFromTop(14));
    slice.removeFromTop(4);
    transientButton.setBounds(slice.removeFromTop(28));
    slice.removeFromTop(4);
    gridButton.setBounds(slice.removeFromTop(28));
    slice.removeFromTop(8);
    sensitivityLabel.setBounds(slice.removeFromTop(14));
    sensitivity.setBounds(slice.removeFromTop(20));
    slice.removeFromTop(4);
    gridLabel.setBounds(slice.removeFromTop(14));
    gridSlices.setBounds(slice.removeFromTop(20));
    slice.removeFromTop(6);
    resliceButton.setBounds(slice.removeFromTop(28));
    slice.removeFromTop(8);
    lengthLabel.setBounds(slice.removeFromTop(14));
    slice.removeFromTop(4);
    for (auto* b : lengthButtons)
    {
        b->setBounds(slice.removeFromTop(28));
        slice.removeFromTop(4);
    }
    sampleBox.setBounds(slice.removeFromTop(26));
    slice.removeFromTop(6);
    previewButton.setBounds(slice.removeFromTop(28));
    slice.removeFromTop(4);
    saveButton.setBounds(slice.removeFromTop(28));
    slice.removeFromTop(6);
    alwaysPlay.setBounds(slice.removeFromTop(20));

    auto wave = wavePanel.reduced(10);
    auto slots = wave.removeFromBottom(36);
    copySlotButton.setBounds(slots.removeFromRight(64));
    slots.removeFromRight(8);
    const int slotW = std::max(28, slots.getWidth() / looplab::kNumSlots);
    for (auto* b : slotButtons)
    {
        b->setBounds(slots.removeFromLeft(slotW).reduced(3, 2));
    }
    wave.removeFromBottom(8);
    waveform.setBounds(wave);

    auto variation = variationPanel.reduced(12);
    variationHeader.setBounds(variation.removeFromTop(22));
    variation.removeFromTop(8);
    generateButton.setBounds(variation.removeFromTop(40));
    variation.removeFromTop(10);

    juce::Slider* knobs[] = { &amount, &ghost, &shuffle, &stutter, &reverseAmt, &pitchAmt, &drop, &swing, &density };
    juce::Label* labels[] = { &amountL, &ghostL, &shuffleL, &stutterL, &reverseL, &pitchL, &dropL, &swingL, &densityL };
    const int cols = 2;
    const int rows = 5;
    const int cellW = variation.getWidth() / cols;
    const int cellH = std::max(64, variation.getHeight() / rows);
    for (int i = 0; i < 9; ++i)
    {
        const int col = i % cols;
        const int row = i / cols;
        auto cell = juce::Rectangle<int>(variation.getX() + col * cellW,
                                         variation.getY() + row * cellH,
                                         cellW, cellH);
        labels[i]->setBounds(cell.removeFromBottom(16));
        const int knob = std::min(56, std::min(cell.getWidth() - 8, cell.getHeight() - 4));
        knobs[i]->setBounds(cell.withSizeKeepingCentre(knob, knob));
    }

    auto editor = editorPanel.reduced(14, 10);
    editorHeader.setBounds(editor.removeFromLeft(130).removeFromTop(22));
    sliceReadout.setBounds(editorHeader.getX(), editorHeader.getBottom() + 8, 130, 20);

    auto placeKnob = [](juce::Rectangle<int>& area, juce::Slider& slider, juce::Label& label)
    {
        auto cell = area.removeFromLeft(110);
        label.setBounds(cell.removeFromBottom(18));
        slider.setBounds(cell.withSizeKeepingCentre(56, 56));
    };
    placeKnob(editor, sliceGain, sliceGainL);
    placeKnob(editor, slicePitch, slicePitchL);

    auto lockArea = editor.removeFromLeft(120).withSizeKeepingCentre(108, 40);
    lockButton.setBounds(lockArea);
    editor.removeFromLeft(8);
    reverseButton.setBounds(editor.removeFromLeft(96).withSizeKeepingCentre(88, 36));
    placeKnob(editor, outputGain, outputL);
}

void LoopshadeEditor::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounter();
    const double dt = std::max(0.0, static_cast<double>(now - lastTickMs) / 1000.0);
    lastTickMs = now;
    processor.tickUiPreview(dt);
    refreshFromModel();
}

void LoopshadeEditor::applySliceSettings()
{
    const juce::ScopedLock lock(processor.getModelLock());
    auto& model = processor.getModel();
    model.sliceSettings.mode = gridButton.getToggleState() ? looplab::SliceMode::Grid
                                                           : looplab::SliceMode::Transient;
    model.sliceSettings.sensitivity = static_cast<float>(sensitivity.getValue());
    model.sliceSettings.gridSlices = static_cast<int>(gridSlices.getValue());
}

void LoopshadeEditor::refreshFromModel()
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

    const bool grid = copy.sliceSettings.mode == looplab::SliceMode::Grid;
    transientButton.setToggleState(!grid, juce::dontSendNotification);
    gridButton.setToggleState(grid, juce::dontSendNotification);
    if (!sensitivity.isMouseButtonDown())
        sensitivity.setValue(copy.sliceSettings.sensitivity, juce::dontSendNotification);
    if (!gridSlices.isMouseButtonDown())
        gridSlices.setValue(copy.sliceSettings.gridSlices, juce::dontSendNotification);

    for (int i = 0; i < lengthButtons.size(); ++i)
        lengthButtons[i]->setToggleState(kBars[i] == copy.bars, juce::dontSendNotification);

    alwaysPlay.setToggleState(copy.alwaysPlay, juce::dontSendNotification);
    if (!outputGain.isMouseButtonDown())
        outputGain.setValue(copy.outputGainDb, juce::dontSendNotification);

    auto setKnob = [](juce::Slider& slider, float value)
    {
        if (!slider.isMouseButtonDown())
            slider.setValue(value, juce::dontSendNotification);
    };
    setKnob(amount, copy.variationParams.amount);
    setKnob(ghost, copy.variationParams.ghost);
    setKnob(shuffle, copy.variationParams.shuffle);
    setKnob(stutter, copy.variationParams.stutter);
    setKnob(reverseAmt, copy.variationParams.reverse);
    setKnob(pitchAmt, copy.variationParams.pitch);
    setKnob(drop, copy.variationParams.drop);
    setKnob(swing, copy.variationParams.swing);
    setKnob(density, copy.variationParams.density);

    for (int i = 0; i < slotButtons.size(); ++i)
    {
        const bool occupied = copy.slots[static_cast<size_t>(i)].occupied;
        slotButtons[i]->setToggleState(i == copy.currentSlot, juce::dontSendNotification);
        slotButtons[i]->getProperties().set("occupied", occupied);
        slotButtons[i]->setColour(juce::TextButton::textColourOffId,
                                  occupied ? shade::accent() : shade::textMuted());
    }
    presetBox.setSelectedId(copy.currentSlot + 2, juce::dontSendNotification);

    const auto& steps = copy.slots[static_cast<size_t>(copy.currentSlot)].steps;
    std::vector<bool> reversed(copy.slices.size(), false);
    for (const auto& step : steps)
    {
        if (step.reverse && step.sliceIndex >= 0 && step.sliceIndex < static_cast<int>(reversed.size()))
            reversed[static_cast<size_t>(step.sliceIndex)] = true;
    }

    float gain = 1.0f;
    float pitch = 0.0f;
    bool reverse = false;
    bool found = false;
    for (const auto& step : steps)
    {
        if (step.sliceIndex == copy.selectedSlice)
        {
            gain = step.gain;
            pitch = step.pitchSemitones;
            reverse = step.reverse;
            found = true;
            break;
        }
    }
    if (!found && copy.selectedStep >= 0 && copy.selectedStep < static_cast<int>(steps.size()))
    {
        const auto& step = steps[static_cast<size_t>(copy.selectedStep)];
        gain = step.gain;
        pitch = step.pitchSemitones;
        reverse = step.reverse;
    }
    if (!sliceGain.isMouseButtonDown())
        sliceGain.setValue(gain, juce::dontSendNotification);
    if (!slicePitch.isMouseButtonDown())
        slicePitch.setValue(pitch, juce::dontSendNotification);
    reverseButton.setToggleState(reverse, juce::dontSendNotification);

    const bool locked = copy.selectedSlice >= 0 && copy.selectedSlice < static_cast<int>(copy.slices.size())
                        && copy.slices[static_cast<size_t>(copy.selectedSlice)].locked;
    lockButton.setToggleState(locked, juce::dontSendNotification);
    lockButton.setButtonText(locked ? "Unlock" : "Lock");

    const int sliceCount = static_cast<int>(copy.slices.size());
    if (sliceCount > 0)
        sliceReadout.setText("SLICE " + juce::String(copy.selectedSlice + 1) + "/" + juce::String(sliceCount),
                             juce::dontSendNotification);
    else
        sliceReadout.setText("SLICE -", juce::dontSendNotification);

    const looplab::AudioClip* clip = nullptr;
    if (!copy.samples.empty())
        clip = &copy.samples[static_cast<size_t>(copy.activeSample)].clip;
    const bool moving = processor.getHostIsPlaying() || processor.isPreviewing();
    const int playhead = moving ? processor.getPlayheadSample() : -1;
    waveform.setClip(clip, copy.slices, reversed, copy.selectedSlice, playhead);

    bpmLabel.setText(juce::String(processor.getHostBpm(), 0) + " BPM", juce::dontSendNotification);
    status.setText(processor.getStatus(), juce::dontSendNotification);
    previewButton.setButtonText(processor.isPreviewing() ? "Stop" : "Preview");
    previewButton.setToggleState(processor.isPreviewing(), juce::dontSendNotification);
    generateButton.setToggleState(true, juce::dontSendNotification);
}

bool LoopshadeEditor::isAudioFile(const juce::String& path) const
{
    return kAudioExts.contains(juce::File(path).getFileExtension().toLowerCase());
}

bool LoopshadeEditor::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& f : files)
        if (isAudioFile(f))
            return true;
    return false;
}

void LoopshadeEditor::filesDropped(const juce::StringArray& files, int, int)
{
    juce::StringArray audio;
    for (const auto& f : files)
        if (isAudioFile(f))
            audio.add(f);
    processor.loadSampleFiles(audio);
    refreshFromModel();
}

void LoopshadeEditor::loadClicked()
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

void LoopshadeEditor::exportClicked()
{
    chooser = std::make_unique<juce::FileChooser>("Save loop as WAV",
                                                  juce::File::getSpecialLocation(juce::File::userMusicDirectory)
                                                      .getChildFile("Loopshade-loop.wav"),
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

void LoopshadeEditor::dragExportClicked()
{
    auto file = processor.writeTempLoopWav();
    if (file.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false);
    refreshFromModel();
}
