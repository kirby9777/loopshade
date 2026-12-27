#include "UI/WaveformView.h"
#include "Engine/Slicer.h"

void WaveformView::setClip(const looplab::AudioClip* next, const std::vector<looplab::Slice>& nextSlices, int nextPlayhead)
{
    if (next != nullptr)
    {
        clip = *next;
        hasClip = clip.numSamples() > 0;
    }
    else
    {
        clip = {};
        hasClip = false;
    }
    slices = nextSlices;
    playheadSample = nextPlayhead;
    repaint();
}

void WaveformView::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff1b2028));
    g.fillRoundedRectangle(bounds, 8.0f);

    if (!hasClip)
    {
        g.setColour(juce::Colour(0xff9aa3b2));
        g.setFont(juce::Font(juce::FontOptions(16.0f)));
        g.drawFittedText("Drop a WAV, AIFF, FLAC, MP3, or OGG sample here", getLocalBounds(), juce::Justification::centred, 2);
        return;
    }

    const int n = clip.numSamples();
    const int width = std::max(1, getWidth() - 8);
    const float mid = bounds.getCentreY();
    const float amp = bounds.getHeight() * 0.42f;
    const auto mono = looplab::mixToMono(clip);

    g.setColour(juce::Colour(0xff7f8ea3));
    for (int x = 0; x < width; ++x)
    {
        const int start = static_cast<int>((static_cast<long long>(x) * n) / width);
        const int end = static_cast<int>((static_cast<long long>(x + 1) * n) / width);
        float mn = 0.0f, mx = 0.0f;
        for (int i = start; i < end && i < n; ++i)
        {
            const float v = mono[static_cast<size_t>(i)];
            mn = std::min(mn, v);
            mx = std::max(mx, v);
        }
        const float xPos = 4.0f + static_cast<float>(x);
        g.drawLine(xPos, mid - mx * amp, xPos, mid - mn * amp, 1.0f);
    }

    g.setColour(juce::Colour(0xffe0a14a));
    for (const auto& slice : slices)
    {
        if (slice.sampleIndex < 0)
            continue;
        const float x = 4.0f + (static_cast<float>(slice.startSample) / static_cast<float>(n)) * static_cast<float>(width);
        g.drawLine(x, 6.0f, x, bounds.getHeight() - 6.0f, 1.2f);
    }

    if (playheadSample >= 0 && playheadSample < n)
    {
        const float x = 4.0f + (static_cast<float>(playheadSample) / static_cast<float>(n)) * static_cast<float>(width);
        g.setColour(juce::Colour(0xfff2efe6));
        g.drawLine(x, 4.0f, x, bounds.getHeight() - 4.0f, 1.5f);
    }
}

void WaveformView::mouseDown(const juce::MouseEvent& event)
{
    if (!hasClip || slices.empty() || !onSliceClicked)
        return;

    const int n = std::max(1, clip.numSamples());
    const int sample = juce::jlimit(0, n - 1, static_cast<int>((event.position.x / static_cast<float>(std::max(1, getWidth()))) * n));
    int best = 0;
    for (int i = 0; i < static_cast<int>(slices.size()); ++i)
    {
        if (sample >= slices[static_cast<size_t>(i)].startSample && sample < slices[static_cast<size_t>(i)].endSample)
        {
            best = i;
            break;
        }
    }
    onSliceClicked(best);
}
