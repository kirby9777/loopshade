#include "UI/WaveformView.h"
#include "Engine/Slicer.h"

void WaveformView::setClip(const looplab::AudioClip* next,
                           const std::vector<looplab::Slice>& nextSlices,
                           const std::vector<bool>& nextReversed,
                           int nextSelected,
                           int nextPlayhead)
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
    reversed = nextReversed;
    selectedSlice = nextSelected;
    playheadSample = nextPlayhead;
    repaint();
}

juce::Rectangle<float> WaveformView::sliceBounds(int index) const
{
    if (!hasClip || index < 0 || index >= static_cast<int>(slices.size()))
        return {};

    const int n = std::max(1, clip.numSamples());
    const auto area = getLocalBounds().toFloat().reduced(8.0f, 6.0f);
    const auto& slice = slices[static_cast<size_t>(index)];
    const float x0 = area.getX() + (static_cast<float>(slice.startSample) / static_cast<float>(n)) * area.getWidth();
    const float x1 = area.getX() + (static_cast<float>(slice.endSample) / static_cast<float>(n)) * area.getWidth();
    return { x0, area.getY(), std::max(1.0f, x1 - x0), area.getHeight() };
}

juce::Rectangle<float> WaveformView::padlockBounds(int index) const
{
    auto slice = sliceBounds(index);
    if (slice.getWidth() < 14.0f)
        return {};
    const float size = std::min(18.0f, slice.getWidth() - 4.0f);
    return { slice.getCentreX() - size * 0.5f, slice.getY() + 16.0f, size, size };
}

int WaveformView::sliceAt(juce::Point<float> pos) const
{
    if (!hasClip || slices.empty())
        return -1;

    const int n = std::max(1, clip.numSamples());
    const auto area = getLocalBounds().toFloat().reduced(8.0f, 6.0f);
    const int sample = juce::jlimit(0, n - 1, static_cast<int>(((pos.x - area.getX()) / std::max(1.0f, area.getWidth())) * n));
    for (int i = 0; i < static_cast<int>(slices.size()); ++i)
    {
        const auto& slice = slices[static_cast<size_t>(i)];
        if (sample >= slice.startSample && sample < slice.endSample)
            return i;
    }
    return static_cast<int>(slices.size()) - 1;
}

void WaveformView::drawPadlock(juce::Graphics& g, juce::Rectangle<float> bounds, bool locked) const
{
    if (bounds.isEmpty())
        return;

    const float x = bounds.getX();
    const float y = bounds.getY();
    const float w = bounds.getWidth();
    const float h = bounds.getHeight();
    const auto colour = locked ? shade::accent() : shade::textSecondary();
    g.setColour(colour);

    const float bodyX = x + w * 0.18f;
    const float bodyY = y + h * 0.46f;
    const float bodyW = w * 0.64f;
    const float bodyH = h * 0.42f;
    auto body = juce::Rectangle<float>(bodyX, bodyY, bodyW, bodyH);

    juce::Path shackle;
    const float left = bodyX + bodyW * 0.22f;
    const float right = bodyX + bodyW * 0.78f;
    const float archTop = y + h * 0.12f;
    const float archJoin = bodyY + 1.0f;
    shackle.startNewSubPath(left, archJoin);
    shackle.lineTo(left, archTop + h * 0.16f);
    shackle.cubicTo(left, archTop, right, archTop, right, archTop + h * 0.16f);
    if (locked)
        shackle.lineTo(right, archJoin);
    else
        shackle.lineTo(right, archJoin - h * 0.16f);
    g.strokePath(shackle, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (locked)
        g.fillRoundedRectangle(body, 2.0f);
    else
        g.drawRoundedRectangle(body, 2.0f, 1.4f);

    g.setColour(locked ? shade::background() : colour);
    g.fillEllipse(body.getCentreX() - 1.3f, body.getCentreY() - 1.3f, 2.6f, 2.6f);
}

void WaveformView::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(shade::panel());
    g.fillRoundedRectangle(bounds, 10.0f);

    if (!hasClip)
    {
        g.setColour(shade::textSecondary());
        g.setFont(lookAndFeel != nullptr ? lookAndFeel->uiFont(14.0f) : juce::Font(juce::FontOptions(14.0f)));
        g.drawFittedText("Drop a WAV, AIFF, FLAC, MP3, or OGG sample here",
                         getLocalBounds(), juce::Justification::centred, 2);
        return;
    }

    const int n = clip.numSamples();
    const auto area = getLocalBounds().toFloat().reduced(8.0f, 6.0f);
    const auto mono = looplab::mixToMono(clip);

    for (int i = 0; i < static_cast<int>(slices.size()); ++i)
    {
        auto sliceArea = sliceBounds(i);
        const bool locked = slices[static_cast<size_t>(i)].locked;
        const bool isReversed = i < static_cast<int>(reversed.size()) && reversed[static_cast<size_t>(i)];

        if (locked)
        {
            g.setColour(shade::accent().withAlpha(0.25f));
            g.fillRect(sliceArea);
        }
        if (isReversed)
        {
            g.setColour(shade::reverseTint().withAlpha(0.30f));
            g.fillRect(sliceArea);
        }
        if (i == selectedSlice)
        {
            g.setColour(shade::accent().withAlpha(0.18f));
            g.drawRect(sliceArea.reduced(0.5f), 1.4f);
        }
    }

    const float mid = area.getCentreY() + 8.0f;
    const float amp = area.getHeight() * 0.34f;
    const int width = std::max(1, static_cast<int>(area.getWidth()));

    for (int x = 0; x < width; ++x)
    {
        const int start = static_cast<int>((static_cast<long long>(x) * n) / width);
        const int end = static_cast<int>((static_cast<long long>(x + 1) * n) / width);
        float mn = 0.0f, mx = 0.0f;
        const int sliceIndex = sliceAt({ area.getX() + static_cast<float>(x) + 0.5f, mid });
        const bool isReversed = sliceIndex >= 0 && sliceIndex < static_cast<int>(reversed.size())
                                && reversed[static_cast<size_t>(sliceIndex)];
        const bool locked = sliceIndex >= 0 && sliceIndex < static_cast<int>(slices.size())
                            && slices[static_cast<size_t>(sliceIndex)].locked;

        int sampleStart = start;
        int sampleEnd = end;
        if (isReversed && sliceIndex >= 0)
        {
            const auto& slice = slices[static_cast<size_t>(sliceIndex)];
            const int localStart = start - slice.startSample;
            const int localEnd = end - slice.startSample;
            sampleStart = slice.endSample - localEnd;
            sampleEnd = slice.endSample - localStart;
        }

        for (int i = sampleStart; i < sampleEnd && i < n; ++i)
        {
            if (i < 0)
                continue;
            const float v = mono[static_cast<size_t>(i)];
            mn = std::min(mn, v);
            mx = std::max(mx, v);
        }

        const float xPos = area.getX() + static_cast<float>(x);
        g.setColour(locked ? shade::accent() : shade::waveform());
        g.drawLine(xPos, mid - mx * amp, xPos, mid - mn * amp, 1.0f);
    }

    g.setFont(lookAndFeel != nullptr ? lookAndFeel->monoFont(11.0f) : juce::Font(juce::FontOptions(11.0f)));
    for (int i = 0; i < static_cast<int>(slices.size()); ++i)
    {
        auto sliceArea = sliceBounds(i);
        const float x = sliceArea.getX();
        const float dashTop = area.getY() + 14.0f;
        const float dashBottom = area.getBottom() - 4.0f;
        g.setColour(shade::textMuted());
        for (float y = dashTop; y < dashBottom; y += 7.0f)
            g.drawLine(x, y, x, std::min(dashBottom, y + 3.5f), 1.0f);

        if (sliceArea.getWidth() >= 12.0f)
        {
            g.setColour(i == selectedSlice ? shade::accent() : shade::textSecondary());
            g.drawText(juce::String(i + 1),
                       juce::Rectangle<float>(sliceArea.getX(), area.getY(), sliceArea.getWidth(), 14.0f),
                       juce::Justification::centred, false);
        }

        const bool locked = slices[static_cast<size_t>(i)].locked;
        if (locked || sliceArea.getWidth() >= 18.0f)
            drawPadlock(g, padlockBounds(i), locked);
    }

    if (playheadSample >= 0 && playheadSample < n)
    {
        const float x = area.getX() + (static_cast<float>(playheadSample) / static_cast<float>(n)) * area.getWidth();
        g.setColour(shade::accent().withAlpha(0.25f));
        g.drawLine(x, area.getY(), x, area.getBottom(), 4.0f);
        g.setColour(shade::accent());
        g.drawLine(x, area.getY(), x, area.getBottom(), 1.6f);
        juce::Path head;
        head.addTriangle(x - 5.0f, area.getY(), x + 5.0f, area.getY(), x, area.getY() + 8.0f);
        g.fillPath(head);
    }
}

void WaveformView::mouseDown(const juce::MouseEvent& event)
{
    const int slice = sliceAt(event.position);
    if (slice < 0)
        return;

    if (padlockBounds(slice).contains(event.position) && onPadlockClicked)
    {
        onPadlockClicked(slice);
        return;
    }

    if (onSliceClicked)
        onSliceClicked(slice);
}

void WaveformView::mouseMove(const juce::MouseEvent& event)
{
    const int slice = sliceAt(event.position);
    setMouseCursor(slice >= 0 && padlockBounds(slice).contains(event.position)
                       ? juce::MouseCursor::PointingHandCursor
                       : juce::MouseCursor::NormalCursor);
}
