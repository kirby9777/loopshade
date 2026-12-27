#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace looplab
{

enum class SliceMode
{
    Transient = 0,
    Grid = 1
};

struct AudioClip
{
    std::string name;
    double sampleRate = 44100.0;
    std::vector<std::vector<float>> channels;

    int numChannels() const { return static_cast<int>(channels.size()); }
    int numSamples() const
    {
        return channels.empty() ? 0 : static_cast<int>(channels.front().size());
    }

    float sampleAt(int channel, int index) const
    {
        if (channels.empty() || index < 0)
            return 0.0f;

        const int ch = std::min(channel, numChannels() - 1);
        const auto& data = channels[static_cast<size_t>(ch)];
        if (index >= static_cast<int>(data.size()))
            return 0.0f;
        return data[static_cast<size_t>(index)];
    }
};

struct Slice
{
    int sampleIndex = 0;
    int startSample = 0;
    int endSample = 0;
    bool locked = false;

    int length() const { return std::max(0, endSample - startSample); }
};

struct Step
{
    int sliceIndex = -1;
    float gain = 1.0f;
    float pitchSemitones = 0.0f;
    bool reverse = false;
    bool locked = false;

    bool isActive() const { return sliceIndex >= 0 && gain > 0.0001f; }
};

struct VariationParams
{
    float amount = 0.55f;
    float shuffle = 0.65f;
    float stutter = 0.35f;
    float reverse = 0.20f;
    float pitch = 0.25f;
    float drop = 0.18f;
    float ghost = 0.30f;
    float swing = 0.20f;
    float density = 0.85f;
    std::uint32_t seed = 1;
};

struct Variation
{
    bool occupied = false;
    std::string name;
    std::vector<Step> steps;
    float swing = 0.0f;
};

inline constexpr int kNumSlots = 8;
inline constexpr int kStepsPerBar = 16;
inline constexpr int kMaxSlices = 64;
inline constexpr int kMaxVoices = 16;

inline int clampBars(int bars)
{
    if (bars <= 1) return 1;
    if (bars <= 2) return 2;
    if (bars <= 4) return 4;
    return 8;
}

inline int stepsForBars(int bars)
{
    return clampBars(bars) * kStepsPerBar;
}

inline float clampf(float v, float lo, float hi)
{
    return std::max(lo, std::min(hi, v));
}

} // namespace looplab
