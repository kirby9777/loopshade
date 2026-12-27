#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "SampleIO.h"
#include "Engine/Variation.h"

namespace
{
constexpr auto kGainId = "gain";

double stepStartPpq(int stepIndex, float swing)
{
    const double base = static_cast<double>(stepIndex) * 0.25;
    if ((stepIndex % 2) == 1)
        return base + static_cast<double>(looplab::clampf(swing, 0.0f, 1.0f)) * 0.12;
    return base;
}
}

juce::AudioProcessorValueTreeState::ParameterLayout LoopshadeProcessor::createLayout()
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

LoopshadeProcessor::LoopshadeProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createLayout())
{
    looplab::ensureSlots(model);
}

void LoopshadeProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    engine.prepare(sampleRate, samplesPerBlock);
    publishSnapshot();
}

void LoopshadeProcessor::releaseResources()
{
    engine.reset();
}

bool LoopshadeProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void LoopshadeProcessor::applyGainFromParameter()
{
    if (auto* p = apvts.getRawParameterValue(kGainId))
        model.outputGainDb = p->load();
}

void LoopshadeProcessor::publishSnapshot()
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

void LoopshadeProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    lastProcessMs.store(juce::Time::getMillisecondCounter());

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
}

juce::AudioProcessorEditor* LoopshadeProcessor::createEditor()
{
    return new LoopshadeEditor(*this);
}

void LoopshadeProcessor::getStateInformation(juce::MemoryBlock& destData)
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

void LoopshadeProcessor::setStateInformation(const void* data, int sizeInBytes)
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
        status = model.samples.empty() ? "Drop a sample, or Load Sample."
                                       : "Restored " + juce::String(static_cast<int>(model.samples.size())) + " sample(s).";
    }

    if (auto* p = apvts.getParameter(kGainId))
        p->setValueNotifyingHost(apvts.getParameterRange(kGainId).convertTo0to1(model.outputGainDb));

    publishSnapshot();
}

juce::String LoopshadeProcessor::loadSampleFiles(const juce::StringArray& paths)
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
        status = "Loaded. Press Play or Preview.";
    return status;
}

void LoopshadeProcessor::selectSample(int index)
{
    {
        const juce::ScopedLock lock(modelLock);
        if (index < 0 || index >= static_cast<int>(model.samples.size()))
            return;
        model.activeSample = index;
    }
    resliceActiveSample();
}

void LoopshadeProcessor::resliceActiveSample()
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
        model.selectedSlice = 0;
        status = "Sliced into " + juce::String(static_cast<int>(model.slices.size()))
                 + " pieces and built a " + juce::String(model.bars) + "-bar loop.";
    }
    publishSnapshot();
}

void LoopshadeProcessor::setBars(int bars)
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

void LoopshadeProcessor::selectSlot(int slot)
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

void LoopshadeProcessor::resetCurrentSlot()
{
    {
        const juce::ScopedLock lock(modelLock);
        looplab::rebuildDefaultLoop(model);
        status = "Reset the current slot to the sliced loop.";
    }
    publishSnapshot();
}

void LoopshadeProcessor::generateVariation()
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

        auto source = slot;
        looplab::applySliceLocks(source, model.slices);
        model.variationParams.seed = model.variationParams.seed * 1664525u + 1013904223u;
        auto generated = looplab::generateVariation(source, model.variationParams, static_cast<int>(model.slices.size()));
        for (size_t i = 0; i < generated.steps.size() && i < slot.steps.size(); ++i)
            generated.steps[i].locked = slot.steps[i].locked;
        generated.occupied = true;
        slot = std::move(generated);
        status = "Generated a new variation in slot "
                 + juce::String::charToString(static_cast<juce::juce_wchar>('A' + model.currentSlot))
                 + ". Locked slices were kept.";
    }
    publishSnapshot();
}

void LoopshadeProcessor::copyCurrentSlotTo(int slot)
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

void LoopshadeProcessor::setPreview(bool shouldPreview)
{
    preview.store(shouldPreview);
    engine.setPreview(shouldPreview);
    const juce::ScopedLock lock(modelLock);
    status = shouldPreview ? "Previewing the current loop." : "Preview stopped.";
}

void LoopshadeProcessor::setAlwaysPlay(bool shouldAlwaysPlay)
{
    const juce::ScopedLock lock(modelLock);
    model.alwaysPlay = shouldAlwaysPlay;
}

juce::String LoopshadeProcessor::exportLoop(const juce::File& file)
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

juce::File LoopshadeProcessor::writeTempLoopWav()
{
    auto file = juce::File::getSpecialLocation(juce::File::tempDirectory)
                    .getChildFile("Loopshade-loop.wav");
    exportLoop(file);
    return file;
}

void LoopshadeProcessor::setSelectedStep(int step)
{
    const juce::ScopedLock lock(modelLock);
    const int n = looplab::stepsForBars(model.bars);
    model.selectedStep = juce::jlimit(0, std::max(0, n - 1), step);
}

void LoopshadeProcessor::setSelectedSlice(int slice)
{
    const juce::ScopedLock lock(modelLock);
    if (model.slices.empty())
    {
        model.selectedSlice = 0;
        return;
    }

    model.selectedSlice = juce::jlimit(0, static_cast<int>(model.slices.size()) - 1, slice);
    auto& steps = model.slots[static_cast<size_t>(model.currentSlot)].steps;
    for (int i = 0; i < static_cast<int>(steps.size()); ++i)
    {
        if (steps[static_cast<size_t>(i)].sliceIndex == model.selectedSlice)
        {
            model.selectedStep = i;
            break;
        }
    }
}

void LoopshadeProcessor::toggleLockSlice(int slice)
{
    {
        const juce::ScopedLock lock(modelLock);
        if (slice < 0 || slice >= static_cast<int>(model.slices.size()))
            return;
        auto& item = model.slices[static_cast<size_t>(slice)];
        item.locked = !item.locked;
        model.selectedSlice = slice;
        status = item.locked ? "Locked slice " + juce::String(slice + 1) + "."
                             : "Unlocked slice " + juce::String(slice + 1) + ".";
    }
    publishSnapshot();
}

void LoopshadeProcessor::toggleLockSelected()
{
    int slice = 0;
    {
        const juce::ScopedLock lock(modelLock);
        slice = model.selectedSlice;
    }
    toggleLockSlice(slice);
}

void LoopshadeProcessor::updateSelectedSlice(float gain, float pitch, bool reverse)
{
    {
        const juce::ScopedLock lock(modelLock);
        auto& steps = model.slots[static_cast<size_t>(model.currentSlot)].steps;
        const int slice = model.selectedSlice;
        bool any = false;
        for (auto& step : steps)
        {
            if (step.sliceIndex != slice)
                continue;
            step.gain = looplab::clampf(gain, 0.0f, 1.5f);
            step.pitchSemitones = looplab::clampf(pitch, -12.0f, 12.0f);
            step.reverse = reverse;
            any = true;
        }
        if (!any && model.selectedStep >= 0 && model.selectedStep < static_cast<int>(steps.size()))
        {
            auto& step = steps[static_cast<size_t>(model.selectedStep)];
            step.gain = looplab::clampf(gain, 0.0f, 1.5f);
            step.pitchSemitones = looplab::clampf(pitch, -12.0f, 12.0f);
            step.reverse = reverse;
        }
    }
    publishSnapshot();
}

void LoopshadeProcessor::tickUiPreview(double deltaSeconds)
{
    if (!preview.load())
        return;

    const auto now = juce::Time::getMillisecondCounter();
    if (now - lastProcessMs.load() < 80)
        return;

    engine.setPreview(true);
    engine.setGate(true);
    engine.advancePreviewClock(hostBpm.load() > 1.0 ? hostBpm.load() : 120.0, deltaSeconds);
}

int LoopshadeProcessor::getPlayheadSample() const
{
    const int stepIndex = engine.currentStep();
    if (stepIndex < 0)
        return -1;

    const juce::ScopedLock lock(modelLock);
    const auto& slot = model.slots[static_cast<size_t>(model.currentSlot)];
    if (stepIndex >= static_cast<int>(slot.steps.size()))
        return -1;

    const auto& step = slot.steps[static_cast<size_t>(stepIndex)];
    if (step.sliceIndex < 0 || step.sliceIndex >= static_cast<int>(model.slices.size()))
        return -1;

    const auto& slice = model.slices[static_cast<size_t>(step.sliceIndex)];
    if (slice.length() <= 1)
        return slice.startSample;

    const double length = static_cast<double>(looplab::clampBars(model.bars)) * 4.0;
    double ppq = engine.currentPpq();
    if (!std::isfinite(ppq) || ppq < 0.0)
        ppq = 0.0;
    double loopPpq = std::fmod(ppq, length);
    if (loopPpq < 0.0)
        loopPpq += length;

    const double start = stepStartPpq(stepIndex, slot.swing);
    const double next = (stepIndex + 1 < static_cast<int>(slot.steps.size()))
                            ? stepStartPpq(stepIndex + 1, slot.swing)
                            : length;
    const double span = std::max(0.0001, next - start);
    const float frac = looplab::clampf(static_cast<float>((loopPpq - start) / span), 0.0f, 1.0f);
    const int offset = static_cast<int>(frac * static_cast<float>(slice.length() - 1));
    return step.reverse ? (slice.endSample - 1 - offset) : (slice.startSample + offset);
}

juce::String LoopshadeProcessor::getStatus() const
{
    const juce::ScopedLock lock(modelLock);
    return status;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LoopshadeProcessor();
}
