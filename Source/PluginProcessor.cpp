#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "SampleIO.h"
#include "Engine/Variation.h"

namespace
{
constexpr auto kGainId = "gain";
}

juce::AudioProcessorValueTreeState::ParameterLayout LoopLabProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { kGainId, 1 },
        "Output",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    return { params.begin(), params.end() };
}

LoopLabProcessor::LoopLabProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createLayout())
{
    looplab::ensureSlots(model);
}

void LoopLabProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    engine.prepare(sampleRate, samplesPerBlock);
    publishSnapshot();
}

void LoopLabProcessor::releaseResources()
{
    engine.reset();
}

bool LoopLabProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void LoopLabProcessor::applyGainFromParameter()
{
    if (auto* p = apvts.getRawParameterValue(kGainId))
        model.outputGainDb = p->load();
}

void LoopLabProcessor::publishSnapshot()
{
    auto snap = std::make_shared<looplab::PlaybackSnapshot>();
    {
        const juce::ScopedLock lock(modelLock);
        applyGainFromParameter();
        snap->bars = model.bars;
        snap->outputGain = juce::Decibels::decibelsToGain(model.outputGainDb);
        snap->slices = model.slices;
        const auto& slot = model.slots[static_cast<size_t>(model.currentSlot)];
        snap->steps = slot.steps;
        snap->swing = slot.swing;
        snap->clips.reserve(model.samples.size());
        for (const auto& sample : model.samples)
            snap->clips.push_back(sample.clip);
    }
    engine.setSnapshot(std::move(snap));
}

void LoopLabProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            heldNotes.fetch_add(1);
            lastNote.store(msg.getNoteNumber());
        }
        else if (msg.isNoteOff())
        {
            heldNotes.store(std::max(0, heldNotes.load() - 1));
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            heldNotes.store(0);
        }
    }

    bool always = true;
    {
        const juce::ScopedLock lock(modelLock);
        always = model.alwaysPlay;
        applyGainFromParameter();
    }

    looplab::HostTiming timing;
    timing.sampleRate = currentSampleRate;
    timing.numSamples = buffer.getNumSamples();
    timing.bpm = 120.0;
    timing.isPlaying = false;
    timing.ppqPosition = playheadPpq.load();

    if (auto* head = getPlayHead())
    {
        if (auto pos = head->getPosition())
        {
            if (pos->getBpm())
                timing.bpm = *pos->getBpm();
            if (pos->getPpqPosition())
                timing.ppqPosition = *pos->getPpqPosition();
            timing.isPlaying = pos->getIsPlaying();
        }
    }

    hostBpm.store(timing.bpm);
    hostPlaying.store(timing.isPlaying);
    playheadPpq.store(timing.ppqPosition);

    const bool midiGate = heldNotes.load() > 0;
    engine.setPreview(preview.load());
    engine.setGate(always || midiGate || preview.load());
    engine.setTranspose(midiGate ? (lastNote.load() - 60) : 0);

    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    engine.process(left, right, buffer.getNumSamples(), timing);

    if (right == nullptr && buffer.getNumChannels() == 1)
    {
        // already wrote mono to channel 0
    }
}

juce::AudioProcessorEditor* LoopLabProcessor::createEditor()
{
    return new LoopLabEditor(*this);
}

void LoopLabProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ValueTree tree;
    {
        const juce::ScopedLock lock(modelLock);
        applyGainFromParameter();
        tree = looplab::modelToValueTree(model);
    }
    tree.setProperty("gainDb", model.outputGainDb, nullptr);

    if (auto xml = tree.createXml())
        copyXmlToBinary(*xml, destData);
}

void LoopLabProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml == nullptr)
        return;

    auto tree = juce::ValueTree::fromXml(*xml);
    looplab::ProjectModel loaded;
    juce::String error;
    if (!looplab::modelFromValueTree(tree, loaded, error))
    {
        const juce::ScopedLock lock(modelLock);
        status = error;
        return;
    }

    {
        const juce::ScopedLock lock(modelLock);
        model = std::move(loaded);
        status = model.samples.empty() ? "Drop a sample here, or click Load samples."
                                       : "Restored " + juce::String(static_cast<int>(model.samples.size())) + " sample(s).";
    }

    if (auto* p = apvts.getParameter(kGainId))
        p->setValueNotifyingHost(apvts.getParameterRange(kGainId).convertTo0to1(model.outputGainDb));

    publishSnapshot();
}

juce::String LoopLabProcessor::loadSampleFiles(const juce::StringArray& paths)
{
    juce::StringArray errors;
    int loaded = 0;

    for (const auto& path : paths)
    {
        juce::File file(path);
        looplab::AudioClip clip;
        juce::String error;
        if (!looplab::loadClipFromFile(file, clip, error))
        {
            errors.add(error);
            continue;
        }

        looplab::SampleSlot slot;
        slot.clip = std::move(clip);
        slot.sourcePath = file.getFullPathName();

        const juce::ScopedLock lock(modelLock);
        model.samples.push_back(std::move(slot));
        model.activeSample = static_cast<int>(model.samples.size()) - 1;
        ++loaded;
    }

    if (loaded > 0)
        resliceActiveSample();

    const juce::ScopedLock lock(modelLock);
    if (loaded == 0)
        status = errors.isEmpty() ? "No samples were loaded." : errors.joinIntoString(" ");
    else
        status = "Loaded " + juce::String(loaded) + " sample(s). Press Play in FL Studio, or use Preview.";
    return status;
}

void LoopLabProcessor::selectSample(int index)
{
    {
        const juce::ScopedLock lock(modelLock);
        if (index < 0 || index >= static_cast<int>(model.samples.size()))
            return;
        model.activeSample = index;
    }
    resliceActiveSample();
}

void LoopLabProcessor::resliceActiveSample()
{
    {
        const juce::ScopedLock lock(modelLock);
        if (model.samples.empty())
        {
            model.slices.clear();
            status = "Load a sample before slicing.";
            return;
        }

        model.activeSample = juce::jlimit(0, static_cast<int>(model.samples.size()) - 1, model.activeSample);
        const auto& clip = model.samples[static_cast<size_t>(model.activeSample)].clip;
        model.slices = looplab::sliceClip(model.activeSample, clip, model.sliceSettings);
        looplab::rebuildDefaultLoop(model);
        model.selectedStep = 0;
        status = "Sliced into " + juce::String(static_cast<int>(model.slices.size()))
                 + " pieces and built a " + juce::String(model.bars) + "-bar loop.";
    }
    publishSnapshot();
}

void LoopLabProcessor::setBars(int bars)
{
    {
        const juce::ScopedLock lock(modelLock);
        model.bars = looplab::clampBars(bars);
        const int numSlices = static_cast<int>(model.slices.size());
        for (auto& slot : model.slots)
            looplab::resizePattern(slot, model.bars, numSlices);
        status = "Loop length set to " + juce::String(model.bars) + " bar(s).";
    }
    publishSnapshot();
}

void LoopLabProcessor::selectSlot(int slot)
{
    {
        const juce::ScopedLock lock(modelLock);
        slot = juce::jlimit(0, looplab::kNumSlots - 1, slot);
        model.currentSlot = slot;
        auto& variation = model.slots[static_cast<size_t>(slot)];
        if (!variation.occupied)
        {
            variation.steps = looplab::makeDefaultPattern(static_cast<int>(model.slices.size()), model.bars);
            variation.occupied = !model.slices.empty();
            variation.swing = 0.0f;
        }
        status = "Slot " + juce::String::charToString(static_cast<juce::juce_wchar>('A' + slot)) + " selected.";
    }
    publishSnapshot();
}

void LoopLabProcessor::generateVariation()
{
    {
        const juce::ScopedLock lock(modelLock);
        if (model.slices.empty())
        {
            status = "Load and slice a sample before generating a variation.";
            return;
        }

        auto& slot = model.slots[static_cast<size_t>(model.currentSlot)];
        if (slot.steps.empty())
            slot.steps = looplab::makeDefaultPattern(static_cast<int>(model.slices.size()), model.bars);

        model.variationParams.seed = model.variationParams.seed * 1664525u + 1013904223u;
        slot = looplab::generateVariation(slot, model.variationParams, static_cast<int>(model.slices.size()));
        slot.occupied = true;
        status = "Generated a new variation in slot "
                 + juce::String::charToString(static_cast<juce::juce_wchar>('A' + model.currentSlot))
                 + ". Locked steps were kept.";
    }
    publishSnapshot();
}

void LoopLabProcessor::copyCurrentSlotTo(int slot)
{
    {
        const juce::ScopedLock lock(modelLock);
        slot = juce::jlimit(0, looplab::kNumSlots - 1, slot);
        model.slots[static_cast<size_t>(slot)] = model.slots[static_cast<size_t>(model.currentSlot)];
        model.slots[static_cast<size_t>(slot)].name = std::string(1, static_cast<char>('A' + slot));
        model.currentSlot = slot;
        status = "Copied the current loop into slot "
                 + juce::String::charToString(static_cast<juce::juce_wchar>('A' + slot)) + ".";
    }
    publishSnapshot();
}

void LoopLabProcessor::setPreview(bool shouldPreview)
{
    preview.store(shouldPreview);
    engine.setPreview(shouldPreview);
    const juce::ScopedLock lock(modelLock);
    status = shouldPreview ? "Previewing the current loop." : "Preview stopped.";
}

void LoopLabProcessor::setAlwaysPlay(bool shouldAlwaysPlay)
{
    const juce::ScopedLock lock(modelLock);
    model.alwaysPlay = shouldAlwaysPlay;
}

juce::String LoopLabProcessor::exportLoop(const juce::File& file)
{
    publishSnapshot();
    const double bpm = hostBpm.load() > 1.0 ? hostBpm.load() : 120.0;
    auto rendered = engine.renderLoop(currentSampleRate > 1.0 ? currentSampleRate : 44100.0, bpm);
    juce::String error;
    if (!looplab::writeWavFile(file, rendered, currentSampleRate > 1.0 ? currentSampleRate : 44100.0, error))
        return error;

    const juce::ScopedLock lock(modelLock);
    status = "Exported " + file.getFileName() + ".";
    return status;
}

juce::File LoopLabProcessor::writeTempLoopWav()
{
    auto file = juce::File::getSpecialLocation(juce::File::tempDirectory)
                    .getChildFile("LoopLab-loop.wav");
    exportLoop(file);
    return file;
}

void LoopLabProcessor::setSelectedStep(int step)
{
    const juce::ScopedLock lock(modelLock);
    const int n = looplab::stepsForBars(model.bars);
    model.selectedStep = juce::jlimit(0, std::max(0, n - 1), step);
}

void LoopLabProcessor::toggleLockSelected()
{
    {
        const juce::ScopedLock lock(modelLock);
        auto& steps = model.slots[static_cast<size_t>(model.currentSlot)].steps;
        if (model.selectedStep < 0 || model.selectedStep >= static_cast<int>(steps.size()))
            return;
        auto& step = steps[static_cast<size_t>(model.selectedStep)];
        step.locked = !step.locked;
        status = step.locked ? "Locked the selected step." : "Unlocked the selected step.";
    }
    publishSnapshot();
}

void LoopLabProcessor::updateSelectedStep(float gain, float pitch, bool reverse)
{
    {
        const juce::ScopedLock lock(modelLock);
        auto& steps = model.slots[static_cast<size_t>(model.currentSlot)].steps;
        if (model.selectedStep < 0 || model.selectedStep >= static_cast<int>(steps.size()))
            return;
        auto& step = steps[static_cast<size_t>(model.selectedStep)];
        step.gain = looplab::clampf(gain, 0.0f, 1.5f);
        step.pitchSemitones = looplab::clampf(pitch, -12.0f, 12.0f);
        step.reverse = reverse;
    }
    publishSnapshot();
}

int LoopLabProcessor::getPlayheadSample() const
{
    const int stepIndex = engine.currentStep();
    if (stepIndex < 0)
        return -1;

    const juce::ScopedLock lock(modelLock);
    const auto& steps = model.slots[static_cast<size_t>(model.currentSlot)].steps;
    if (stepIndex >= static_cast<int>(steps.size()))
        return -1;

    const int sliceIndex = steps[static_cast<size_t>(stepIndex)].sliceIndex;
    if (sliceIndex < 0 || sliceIndex >= static_cast<int>(model.slices.size()))
        return -1;

    return model.slices[static_cast<size_t>(sliceIndex)].startSample;
}

juce::String LoopLabProcessor::getStatus() const
{
    const juce::ScopedLock lock(modelLock);
    return status;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LoopLabProcessor();
}
