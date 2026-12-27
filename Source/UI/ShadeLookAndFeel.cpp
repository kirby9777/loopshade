#include "UI/ShadeLookAndFeel.h"
#include "LoopshadeFonts.h"

namespace
{
juce::Typeface::Ptr loadFace(const void* data, int size)
{
    if (data == nullptr || size <= 0)
        return {};
    return juce::Typeface::createSystemTypefaceFor(data, static_cast<size_t>(size));
}

juce::Font makeFont(juce::Typeface::Ptr face, float height)
{
    if (face != nullptr)
        return juce::Font(juce::FontOptions(face).withHeight(height));
    return juce::Font(juce::FontOptions(height));
}
}

ShadeLookAndFeel::ShadeLookAndFeel()
{
    michroma = loadFace(LoopshadeFonts::MichromaRegular_ttf, LoopshadeFonts::MichromaRegular_ttfSize);
    orbitron = loadFace(LoopshadeFonts::OrbitronVariable_ttf, LoopshadeFonts::OrbitronVariable_ttfSize);
    interMedium = loadFace(LoopshadeFonts::InterMedium_ttf, LoopshadeFonts::InterMedium_ttfSize);
    interSemiBold = loadFace(LoopshadeFonts::InterSemiBold_ttf, LoopshadeFonts::InterSemiBold_ttfSize);
    mono = loadFace(LoopshadeFonts::JetBrainsMonoRegular_ttf, LoopshadeFonts::JetBrainsMonoRegular_ttfSize);

    setColour(juce::ResizableWindow::backgroundColourId, shade::background());
    setColour(juce::TextButton::buttonColourId, shade::panelRaised());
    setColour(juce::TextButton::buttonOnColourId, shade::accent());
    setColour(juce::TextButton::textColourOffId, shade::textPrimary());
    setColour(juce::TextButton::textColourOnId, shade::background());
    setColour(juce::ComboBox::backgroundColourId, shade::panelRaised());
    setColour(juce::ComboBox::textColourId, shade::textPrimary());
    setColour(juce::ComboBox::outlineColourId, shade::border());
    setColour(juce::ComboBox::arrowColourId, shade::textSecondary());
    setColour(juce::Slider::thumbColourId, shade::accent());
    setColour(juce::Slider::rotarySliderFillColourId, shade::accent());
    setColour(juce::Slider::rotarySliderOutlineColourId, shade::knobTrack());
    setColour(juce::Slider::textBoxTextColourId, shade::textPrimary());
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Label::textColourId, shade::textSecondary());
    setColour(juce::PopupMenu::backgroundColourId, shade::panelRaised());
    setColour(juce::PopupMenu::textColourId, shade::textPrimary());
    setColour(juce::PopupMenu::highlightedBackgroundColourId, shade::accent());
    setColour(juce::PopupMenu::highlightedTextColourId, shade::background());
    setColour(juce::ToggleButton::textColourId, shade::textSecondary());
    setColour(juce::ToggleButton::tickColourId, shade::accent());
}

juce::Font ShadeLookAndFeel::logoFont(float height) const
{
    return makeFont(michroma != nullptr ? michroma : orbitron, height);
}

juce::Font ShadeLookAndFeel::uiFont(float height, bool semibold) const
{
    return makeFont(semibold ? interSemiBold : interMedium, height);
}

juce::Font ShadeLookAndFeel::monoFont(float height) const
{
    return makeFont(mono, height);
}

void ShadeLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                        juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                         static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const float arcRadius = radius - 3.0f;

    g.setColour(shade::knobFace());
    g.fillEllipse(centre.x - radius + 5.0f, centre.y - radius + 5.0f, (radius - 5.0f) * 2.0f, (radius - 5.0f) * 2.0f);

    juce::Path track;
    track.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(shade::knobTrack());
    g.strokePath(track, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
    for (int i = 4; i >= 1; --i)
    {
        g.setColour(shade::accent().withAlpha(0.08f * static_cast<float>(i)));
        g.strokePath(value, juce::PathStrokeType(4.0f + static_cast<float>(i) * 2.2f,
                                                 juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour(slider.isEnabled() ? shade::accent() : shade::accentDim());
    g.strokePath(value, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path needle;
    needle.addRoundedRectangle(-1.1f, -arcRadius + 7.0f, 2.2f, arcRadius * 0.42f, 1.0f);
    g.setColour(shade::textPrimary());
    g.fillPath(needle, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
}

void ShadeLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float, float,
                                        const juce::Slider::SliderStyle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                         static_cast<float>(width), static_cast<float>(height));
    const float cy = bounds.getCentreY();
    const float trackH = 4.0f;
    g.setColour(shade::knobTrack());
    g.fillRoundedRectangle(bounds.getX(), cy - trackH * 0.5f, bounds.getWidth(), trackH, 2.0f);
    g.setColour(shade::accent());
    g.fillRoundedRectangle(bounds.getX(), cy - trackH * 0.5f, std::max(0.0f, sliderPos - bounds.getX()), trackH, 2.0f);
    g.setColour(shade::textPrimary());
    g.fillEllipse(sliderPos - 6.0f, cy - 6.0f, 12.0f, 12.0f);
}

void ShadeLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                            bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const bool on = button.getToggleState();
    const bool occupied = static_cast<bool>(button.getProperties().getWithDefault("occupied", false));
    auto fill = on ? shade::accent() : shade::panelRaised();
    if (down)
        fill = fill.brighter(0.08f);
    else if (highlighted)
        fill = on ? fill.brighter(0.05f) : fill.brighter(0.06f);

    g.setColour(fill);
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(on || occupied ? shade::accent() : shade::border());
    g.drawRoundedRectangle(bounds, 6.0f, occupied && !on ? 1.4f : 1.0f);
}

void ShadeLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    g.setFont(getTextButtonFont(button, button.getHeight()));
    g.setColour(button.getToggleState() ? shade::background()
                                        : button.findColour(juce::TextButton::textColourOffId));
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(6, 2), juce::Justification::centred, 1);
}

void ShadeLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool)
{
    auto bounds = button.getLocalBounds().toFloat();
    auto box = bounds.removeFromLeft(18.0f).withSizeKeepingCentre(16.0f, 16.0f);
    g.setColour(button.getToggleState() ? shade::accent() : shade::panelRaised());
    g.fillRoundedRectangle(box, 4.0f);
    g.setColour(highlighted ? shade::accentDim() : shade::border());
    g.drawRoundedRectangle(box, 4.0f, 1.0f);
    if (button.getToggleState())
    {
        g.setColour(shade::background());
        juce::Path tick;
        tick.startNewSubPath(box.getX() + 3.5f, box.getCentreY());
        tick.lineTo(box.getX() + 6.5f, box.getBottom() - 4.0f);
        tick.lineTo(box.getRight() - 3.5f, box.getY() + 4.0f);
        g.strokePath(tick, juce::PathStrokeType(1.8f));
    }

    g.setColour(shade::textSecondary());
    g.setFont(uiFont(12.0f));
    g.drawFittedText(button.getButtonText(), bounds.reduced(6.0f, 0.0f).toNearestInt(),
                     juce::Justification::centredLeft, 1);
}

void ShadeLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                    int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    g.setColour(shade::panelRaised());
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(box.hasKeyboardFocus(true) ? shade::accentDim() : shade::border());
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    juce::Path chevron;
    const float cx = static_cast<float>(width) - 14.0f;
    const float cy = static_cast<float>(height) * 0.5f;
    chevron.startNewSubPath(cx - 4.0f, cy - 2.0f);
    chevron.lineTo(cx, cy + 2.5f);
    chevron.lineTo(cx + 4.0f, cy - 2.0f);
    g.setColour(shade::textSecondary());
    g.strokePath(chevron, juce::PathStrokeType(1.4f));
}

void ShadeLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.setColour(shade::panelRaised());
    g.fillRoundedRectangle(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height), 6.0f);
    g.setColour(shade::border());
    g.drawRoundedRectangle(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f, 6.0f, 1.0f);
}

void ShadeLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                         bool isSeparator, bool isActive, bool isHighlighted, bool isTicked, bool,
                                         const juce::String& text, const juce::String&,
                                         const juce::Drawable*, const juce::Colour*)
{
    if (isSeparator)
    {
        g.setColour(shade::border());
        g.fillRect(area.reduced(8, 0).withHeight(1).withY(area.getCentreY()));
        return;
    }

    auto r = area.reduced(4, 1);
    if (isHighlighted && isActive)
    {
        g.setColour(shade::accent());
        g.fillRoundedRectangle(r.toFloat(), 4.0f);
        g.setColour(shade::background());
    }
    else
    {
        g.setColour(isActive ? shade::textPrimary() : shade::textMuted());
    }

    g.setFont(uiFont(13.0f));
    auto textArea = r.reduced(8, 0);
    if (isTicked)
        textArea.removeFromLeft(12);
    g.drawFittedText(text, textArea, juce::Justification::centredLeft, 1);
}

void ShadeLookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
{
    g.fillAll(label.findColour(juce::Label::backgroundColourId));
    if (!label.isBeingEdited())
    {
        g.setColour(label.findColour(juce::Label::textColourId));
        g.setFont(getLabelFont(label));
        g.drawFittedText(label.getText(), label.getLocalBounds(), label.getJustificationType(), 2);
    }
}

juce::Font ShadeLookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight)
{
    return uiFont(juce::jmin(13.0f, static_cast<float>(buttonHeight) * 0.48f), true);
}

juce::Font ShadeLookAndFeel::getLabelFont(juce::Label& label)
{
    if (label.getProperties().contains("mono"))
        return monoFont(12.0f);
    if (label.getProperties().contains("logo"))
        return logoFont(40.0f);
    return uiFont(12.0f);
}

juce::Font ShadeLookAndFeel::getComboBoxFont(juce::ComboBox&)
{
    return uiFont(13.0f, true);
}

juce::Font ShadeLookAndFeel::getPopupMenuFont()
{
    return uiFont(13.0f);
}

juce::Label* ShadeLookAndFeel::createSliderTextBox(juce::Slider& slider)
{
    auto* label = LookAndFeel_V4::createSliderTextBox(slider);
    label->getProperties().set("mono", true);
    label->setFont(monoFont(12.0f));
    label->setColour(juce::Label::textColourId, shade::textPrimary());
    return label;
}
