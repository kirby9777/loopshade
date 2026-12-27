#include "ProjectState.h"
#include "SampleIO.h"

namespace looplab
{
namespace
{
juce::Identifier id(const char* name) { return juce::Identifier(name); }

void writeStep(juce::ValueTree& parent, const Step& step)
{
    juce::ValueTree t(id("STEP"));
    t.setProperty(id("slice"), step.sliceIndex, nullptr);
    t.setProperty(id("gain"), step.gain, nullptr);
    t.setProperty(id("pitch"), step.pitchSemitones, nullptr);
    t.setProperty(id("reverse"), step.reverse, nullptr);
    t.setProperty(id("locked"), step.locked, nullptr);
    parent.appendChild(t, nullptr);
}

Step readStep(const juce::ValueTree& t)
{
    Step s;
    s.sliceIndex = static_cast<int>(t.getProperty(id("slice"), -1));
    s.gain = static_cast<float>(t.getProperty(id("gain"), 1.0f));
    s.pitchSemitones = static_cast<float>(t.getProperty(id("pitch"), 0.0f));
    s.reverse = static_cast<bool>(t.getProperty(id("reverse"), false));
    s.locked = static_cast<bool>(t.getProperty(id("locked"), false));
    return s;
}
} // namespace

void ensureSlots(ProjectModel& model)
{
    static constexpr const char* names[] = { "A", "B", "C", "D", "E", "F", "G", "H" };
    for (int i = 0; i < kNumSlots; ++i)
    {
        if (model.slots[static_cast<size_t>(i)].name.empty())
            model.slots[static_cast<size_t>(i)].name = names[i];
    }
    model.bars = clampBars(model.bars);
    model.currentSlot = juce::jlimit(0, kNumSlots - 1, model.currentSlot);
}

void rebuildDefaultLoop(ProjectModel& model)
{
    ensureSlots(model);
    const int numSlices = static_cast<int>(model.slices.size());
    auto& slot = model.slots[static_cast<size_t>(model.currentSlot)];
    slot.occupied = numSlices > 0;
    slot.steps = makeDefaultPattern(numSlices, model.bars);
    slot.swing = 0.0f;
}

juce::ValueTree modelToValueTree(const ProjectModel& model)
{
    juce::ValueTree root(id("LOOPSHADE"));
    root.setProperty(id("version"), 2, nullptr);
    root.setProperty(id("activeSample"), model.activeSample, nullptr);
    root.setProperty(id("sliceMode"), static_cast<int>(model.sliceSettings.mode), nullptr);
    root.setProperty(id("gridSlices"), model.sliceSettings.gridSlices, nullptr);
    root.setProperty(id("sensitivity"), model.sliceSettings.sensitivity, nullptr);
    root.setProperty(id("bars"), model.bars, nullptr);
    root.setProperty(id("gainDb"), model.outputGainDb, nullptr);
    root.setProperty(id("alwaysPlay"), model.alwaysPlay, nullptr);
    root.setProperty(id("currentSlot"), model.currentSlot, nullptr);
    root.setProperty(id("selectedStep"), model.selectedStep, nullptr);
    root.setProperty(id("selectedSlice"), model.selectedSlice, nullptr);

    root.setProperty(id("varAmount"), model.variationParams.amount, nullptr);
    root.setProperty(id("varShuffle"), model.variationParams.shuffle, nullptr);
    root.setProperty(id("varStutter"), model.variationParams.stutter, nullptr);
    root.setProperty(id("varReverse"), model.variationParams.reverse, nullptr);
    root.setProperty(id("varPitch"), model.variationParams.pitch, nullptr);
    root.setProperty(id("varDrop"), model.variationParams.drop, nullptr);
    root.setProperty(id("varGhost"), model.variationParams.ghost, nullptr);
    root.setProperty(id("varSwing"), model.variationParams.swing, nullptr);
    root.setProperty(id("varDensity"), model.variationParams.density, nullptr);
    root.setProperty(id("varSeed"), static_cast<int>(model.variationParams.seed), nullptr);

    juce::ValueTree samples(id("SAMPLES"));
    for (const auto& sample : model.samples)
    {
        juce::ValueTree s(id("SAMPLE"));
        s.setProperty(id("name"), juce::String(sample.clip.name), nullptr);
        s.setProperty(id("path"), sample.sourcePath, nullptr);
        s.setProperty(id("rate"), sample.clip.sampleRate, nullptr);
        const auto wav = encodeClipToWav(sample.clip);
        s.setProperty(id("wav"), wav.toBase64Encoding(), nullptr);
        samples.appendChild(s, nullptr);
    }
    root.appendChild(samples, nullptr);

    juce::ValueTree slices(id("SLICES"));
    for (const auto& slice : model.slices)
    {
        juce::ValueTree s(id("SLICE"));
        s.setProperty(id("sample"), slice.sampleIndex, nullptr);
        s.setProperty(id("start"), slice.startSample, nullptr);
        s.setProperty(id("end"), slice.endSample, nullptr);
        s.setProperty(id("locked"), slice.locked, nullptr);
        slices.appendChild(s, nullptr);
    }
    root.appendChild(slices, nullptr);

    juce::ValueTree slots(id("SLOTS"));
    for (int i = 0; i < kNumSlots; ++i)
    {
        const auto& slot = model.slots[static_cast<size_t>(i)];
        juce::ValueTree t(id("SLOT"));
        t.setProperty(id("occupied"), slot.occupied, nullptr);
        t.setProperty(id("name"), juce::String(slot.name), nullptr);
        t.setProperty(id("swing"), slot.swing, nullptr);
        for (const auto& step : slot.steps)
            writeStep(t, step);
        slots.appendChild(t, nullptr);
    }
    root.appendChild(slots, nullptr);
    return root;
}

bool modelFromValueTree(const juce::ValueTree& tree, ProjectModel& model, juce::String& error)
{
    if (!tree.hasType(id("LOOPSHADE")) && !tree.hasType(id("LOOPLAB")))
    {
        error = "This project data is not a Loopshade state.";
        return false;
    }

    ProjectModel next;
    next.activeSample = static_cast<int>(tree.getProperty(id("activeSample"), 0));
    next.sliceSettings.mode = static_cast<SliceMode>(static_cast<int>(tree.getProperty(id("sliceMode"), 0)));
    next.sliceSettings.gridSlices = static_cast<int>(tree.getProperty(id("gridSlices"), 16));
    next.sliceSettings.sensitivity = static_cast<float>(tree.getProperty(id("sensitivity"), 0.55f));
    next.bars = clampBars(static_cast<int>(tree.getProperty(id("bars"), 1)));
    next.outputGainDb = static_cast<float>(tree.getProperty(id("gainDb"), 0.0f));
    next.alwaysPlay = static_cast<bool>(tree.getProperty(id("alwaysPlay"), true));
    next.currentSlot = static_cast<int>(tree.getProperty(id("currentSlot"), 0));
    next.selectedStep = static_cast<int>(tree.getProperty(id("selectedStep"), 0));
    next.selectedSlice = static_cast<int>(tree.getProperty(id("selectedSlice"), 0));
    next.variationParams.amount = static_cast<float>(tree.getProperty(id("varAmount"), 0.55f));
    next.variationParams.shuffle = static_cast<float>(tree.getProperty(id("varShuffle"), 0.65f));
    next.variationParams.stutter = static_cast<float>(tree.getProperty(id("varStutter"), 0.35f));
    next.variationParams.reverse = static_cast<float>(tree.getProperty(id("varReverse"), 0.20f));
    next.variationParams.pitch = static_cast<float>(tree.getProperty(id("varPitch"), 0.25f));
    next.variationParams.drop = static_cast<float>(tree.getProperty(id("varDrop"), 0.18f));
    next.variationParams.ghost = static_cast<float>(tree.getProperty(id("varGhost"), 0.30f));
    next.variationParams.swing = static_cast<float>(tree.getProperty(id("varSwing"), 0.20f));
    next.variationParams.density = static_cast<float>(tree.getProperty(id("varDensity"), 0.85f));
    next.variationParams.seed = static_cast<std::uint32_t>(static_cast<int>(tree.getProperty(id("varSeed"), 1)));

    const auto samples = tree.getChildWithName(id("SAMPLES"));
    for (int i = 0; i < samples.getNumChildren(); ++i)
    {
        const auto s = samples.getChild(i);
        SampleSlot slot;
        slot.sourcePath = s.getProperty(id("path")).toString();
        const auto name = s.getProperty(id("name")).toString();
        juce::MemoryBlock wav;
        if (!wav.fromBase64Encoding(s.getProperty(id("wav")).toString())
            || !loadClipFromMemory(wav.getData(), wav.getSize(), name, slot.clip, error))
        {
            if (slot.sourcePath.isNotEmpty())
            {
                juce::File file(slot.sourcePath);
                if (!file.existsAsFile() || !loadClipFromFile(file, slot.clip, error))
                    return false;
            }
            else
            {
                return false;
            }
        }
        next.samples.push_back(std::move(slot));
    }

    const auto slices = tree.getChildWithName(id("SLICES"));
    for (int i = 0; i < slices.getNumChildren(); ++i)
    {
        const auto s = slices.getChild(i);
        Slice slice;
        slice.sampleIndex = static_cast<int>(s.getProperty(id("sample"), 0));
        slice.startSample = static_cast<int>(s.getProperty(id("start"), 0));
        slice.endSample = static_cast<int>(s.getProperty(id("end"), 0));
        slice.locked = static_cast<bool>(s.getProperty(id("locked"), false));
        next.slices.push_back(slice);
    }

    const auto slots = tree.getChildWithName(id("SLOTS"));
    for (int i = 0; i < std::min(kNumSlots, slots.getNumChildren()); ++i)
    {
        const auto t = slots.getChild(i);
        auto& slot = next.slots[static_cast<size_t>(i)];
        slot.occupied = static_cast<bool>(t.getProperty(id("occupied"), false));
        slot.name = t.getProperty(id("name"), juce::String::charToString(static_cast<juce::juce_wchar>('A' + i))).toString().toStdString();
        slot.swing = static_cast<float>(t.getProperty(id("swing"), 0.0f));
        for (int s = 0; s < t.getNumChildren(); ++s)
            slot.steps.push_back(readStep(t.getChild(s)));
    }

    ensureSlots(next);
    if (!next.samples.empty())
        next.activeSample = juce::jlimit(0, static_cast<int>(next.samples.size()) - 1, next.activeSample);
    else
        next.activeSample = 0;

    if (!next.slices.empty())
        next.selectedSlice = juce::jlimit(0, static_cast<int>(next.slices.size()) - 1, next.selectedSlice);
    else
        next.selectedSlice = 0;

    // Older LoopLab projects stored locks on steps. Promote those to slice locks.
    for (int i = 0; i < static_cast<int>(next.slices.size()); ++i)
    {
        if (next.slices[static_cast<size_t>(i)].locked)
            continue;
        for (const auto& slot : next.slots)
        {
            for (const auto& step : slot.steps)
            {
                if (step.locked && step.sliceIndex == i)
                {
                    next.slices[static_cast<size_t>(i)].locked = true;
                    break;
                }
            }
            if (next.slices[static_cast<size_t>(i)].locked)
                break;
        }
    }

    model = std::move(next);
    return true;
}

} // namespace looplab
