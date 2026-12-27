#pragma once

#include "Engine/Types.h"

#include <juce_audio_formats/juce_audio_formats.h>

namespace looplab
{

bool loadClipFromFile(const juce::File& file, AudioClip& clip, juce::String& error);
bool loadClipFromMemory(const void* data, size_t size, const juce::String& name, AudioClip& clip, juce::String& error);
juce::MemoryBlock encodeClipToWav(const AudioClip& clip);
bool writeWavFile(const juce::File& file, const std::vector<std::vector<float>>& channels, double sampleRate, juce::String& error);

} // namespace looplab
