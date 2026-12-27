#include "SampleIO.h"

namespace looplab
{
namespace
{
constexpr int kMaxSampleSeconds = 90;

bool fillClipFromReader(juce::AudioFormatReader& reader, const juce::String& name, AudioClip& clip, juce::String& error)
{
    if (reader.sampleRate <= 0.0 || reader.lengthInSamples <= 0)
    {
        error = "That file has no audio.";
        return false;
    }

    const auto maxSamples = static_cast<juce::int64>(reader.sampleRate * kMaxSampleSeconds);
    const int samples = static_cast<int>(std::min(reader.lengthInSamples, maxSamples));
    const int channels = std::max(1, std::min(2, static_cast<int>(reader.numChannels)));

    juce::AudioBuffer<float> buffer(channels, samples);
    reader.read(&buffer, 0, samples, 0, true, true);

    clip = {};
    clip.name = name.toStdString();
    clip.sampleRate = reader.sampleRate;
    clip.channels.resize(static_cast<size_t>(channels));
    for (int ch = 0; ch < channels; ++ch)
    {
        clip.channels[static_cast<size_t>(ch)].assign(buffer.getReadPointer(ch),
                                                      buffer.getReadPointer(ch) + samples);
    }
    return true;
}

std::unique_ptr<juce::AudioFormatWriter> makeWavWriter(std::unique_ptr<juce::OutputStream>& stream,
                                                      double sampleRate,
                                                      int numChannels,
                                                      int bits)
{
    juce::WavAudioFormat wav;
    auto options = juce::AudioFormatWriterOptions{}
                       .withSampleRate(sampleRate)
                       .withNumChannels(numChannels)
                       .withBitsPerSample(bits);
    return wav.createWriterFor(stream, options);
}
} // namespace

bool loadClipFromFile(const juce::File& file, AudioClip& clip, juce::String& error)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr)
    {
        error = "Could not read " + file.getFileName() + ". Use WAV, AIFF, FLAC, MP3, or OGG.";
        return false;
    }

    return fillClipFromReader(*reader, file.getFileNameWithoutExtension(), clip, error);
}

bool loadClipFromMemory(const void* data, size_t size, const juce::String& name, AudioClip& clip, juce::String& error)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    auto stream = std::make_unique<juce::MemoryInputStream>(data, size, false);
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(std::move(stream)));
    if (reader == nullptr)
    {
        error = "Saved sample data could not be decoded.";
        return false;
    }

    return fillClipFromReader(*reader, name, clip, error);
}

juce::MemoryBlock encodeClipToWav(const AudioClip& clip)
{
    juce::MemoryBlock block;
    if (clip.numSamples() <= 0 || clip.numChannels() <= 0)
        return block;

    juce::AudioBuffer<float> buffer(clip.numChannels(), clip.numSamples());
    for (int ch = 0; ch < clip.numChannels(); ++ch)
        buffer.copyFrom(ch, 0, clip.channels[static_cast<size_t>(ch)].data(), clip.numSamples());

    auto raw = std::make_unique<juce::MemoryOutputStream>(block, false);
    std::unique_ptr<juce::OutputStream> stream = std::move(raw);
    auto writer = makeWavWriter(stream, clip.sampleRate, clip.numChannels(), 16);
    if (writer == nullptr)
        return {};

    writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
    writer.reset();
    return block;
}

bool writeWavFile(const juce::File& file, const std::vector<std::vector<float>>& channels, double sampleRate, juce::String& error)
{
    if (channels.empty() || channels.front().empty())
    {
        error = "There is no loop to export yet.";
        return false;
    }

    file.deleteFile();
    file.getParentDirectory().createDirectory();

    std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
    if (stream == nullptr)
    {
        error = "Could not write " + file.getFullPathName();
        return false;
    }

    const int numChannels = static_cast<int>(channels.size());
    const int numSamples = static_cast<int>(channels.front().size());
    juce::AudioBuffer<float> buffer(numChannels, numSamples);
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const int n = std::min(numSamples, static_cast<int>(channels[static_cast<size_t>(ch)].size()));
        buffer.copyFrom(ch, 0, channels[static_cast<size_t>(ch)].data(), n);
    }

    auto writer = makeWavWriter(stream, sampleRate, numChannels, 24);
    if (writer == nullptr)
    {
        error = "Could not create a WAV writer.";
        return false;
    }

    writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
    return true;
}

} // namespace looplab
