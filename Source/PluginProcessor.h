#pragma once

#include "Engine/LoopEngine.h"
#include "ProjectState.h"

#include <juce_audio_processors/juce_audio_processors.h>

class LoopshadeProcessor : public juce::AudioProcessor
{
public:
    LoopshadeProcessor();
    ~LoopshadeProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    using AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    juce::CriticalSection& getModelLock() { return modelLock; }
    looplab::ProjectModel& getModel() { return model; }

    juce::String loadSampleFiles(const juce::StringArray& paths);
    void selectSample(int index);
    void resliceActiveSample();
    void setBars(int bars);
    void selectSlot(int slot);
    void resetCurrentSlot();
    void generateVariation();
    void copyCurrentSlotTo(int slot);
    void setPreview(bool shouldPreview);
    bool isPreviewing() const { return preview; }
    void setAlwaysPlay(bool shouldAlwaysPlay);
    juce::String exportLoop(const juce::File& file);
    juce::File writeTempLoopWav();
    void setSelectedStep(int step);
    void setSelectedSlice(int slice);
    void toggleLockSlice(int slice);
    void toggleLockSelected();
    void updateSelectedSlice(float gain, float pitch, bool reverse);
    void publishSnapshot();
    void tickUiPreview(double deltaSeconds);

    double getHostBpm() const { return hostBpm.load(); }
    bool getHostIsPlaying() const { return hostPlaying.load(); }
    double getPlayheadPpq() const { return playheadPpq.load(); }
    int getCurrentStep() const { return engine.currentStep(); }
    int getPlayheadSample() const;
    juce::String getStatus() const;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void applyGainFromParameter();

    looplab::ProjectModel model;
    looplab::LoopEngine engine;
    juce::CriticalSection modelLock;
    juce::String status { "Drop a sample, or Load Sample." };

    std::atomic<double> hostBpm { 120.0 };
    std::atomic<bool> hostPlaying { false };
    std::atomic<double> playheadPpq { 0.0 };
    std::atomic<bool> preview { false };
    std::atomic<int> heldNotes { 0 };
    std::atomic<int> lastNote { 60 };
    std::atomic<juce::uint32> lastProcessMs { 0 };
    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LoopshadeProcessor)
};
