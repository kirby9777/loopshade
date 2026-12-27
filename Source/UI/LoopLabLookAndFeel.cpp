#include "UI/LoopLabLookAndFeel.h"

LoopLabLookAndFeel::LoopLabLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(0xff14171c));
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a313c));
    setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff2efe6));
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff222833));
    setColour(juce::ComboBox::textColourId, juce::Colour(0xfff2efe6));
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff3b4554));
    setColour(juce::Slider::thumbColourId, juce::Colour(0xffe0a14a));
    setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffe0a14a));
    setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff3b4554));
    setColour(juce::Label::textColourId, juce::Colour(0xffd7d2c6));
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff222833));
}

void LoopLabLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                          juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(6.0f);
    const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour(juce::Colour(0xff2a313c));
    g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    juce::Path arc;
    arc.addCentredArc(centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f,
                      rotaryStartAngle, angle, true);
    g.setColour(slider.findColour(juce::Slider::rotarySliderFillColourId));
    g.strokePath(arc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path needle;
    needle.addRoundedRectangle(-1.5f, -radius + 8.0f, 3.0f, radius * 0.55f, 1.2f);
    g.setColour(juce::Colour(0xfff2efe6));
    g.fillPath(needle, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
}

void LoopLabLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                              bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    auto colour = button.findColour(juce::TextButton::buttonColourId);
    if (button.getToggleState())
        colour = juce::Colour(0xffc9842a);
    if (down)
        colour = colour.brighter(0.15f);
    else if (highlighted)
        colour = colour.brighter(0.08f);

    g.setColour(colour);
    g.fillRoundedRectangle(bounds, 6.0f);
    const bool locked = button.getButtonText().containsChar('*');
    g.setColour(locked ? juce::Colour(0xff7dcea0)
                       : (button.getToggleState() ? juce::Colour(0xfff0d7a4) : juce::Colour(0xff4a5566)));
    g.drawRoundedRectangle(bounds, 6.0f, locked || button.getToggleState() ? 1.8f : 1.0f);
}

juce::Font LoopLabLookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight)
{
    return juce::Font(juce::FontOptions(juce::jmin(15.0f, static_cast<float>(buttonHeight) * 0.55f)));
}

juce::Font LoopLabLookAndFeel::getLabelFont(juce::Label&)
{
    return juce::Font(juce::FontOptions(13.0f));
}
