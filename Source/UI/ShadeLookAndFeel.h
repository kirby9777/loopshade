#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace shade
{
inline juce::Colour background() { return juce::Colour(0xff07090C); }
inline juce::Colour panel() { return juce::Colour(0xff0E1116); }
inline juce::Colour panelRaised() { return juce::Colour(0xff151A20); }
inline juce::Colour border() { return juce::Colour(0xff232A31); }
inline juce::Colour textPrimary() { return juce::Colour(0xffE8ECEF); }
inline juce::Colour textSecondary() { return juce::Colour(0xff8A949E); }
inline juce::Colour textMuted() { return juce::Colour(0xff4E5760); }
inline juce::Colour accent() { return juce::Colour(0xffB6FF2E); }
inline juce::Colour accentDim() { return juce::Colour(0xff5E8A17); }
inline juce::Colour knobFace() { return juce::Colour(0xff1A1F25); }
inline juce::Colour knobTrack() { return juce::Colour(0xff2A3138); }
inline juce::Colour waveform() { return juce::Colour(0xffC9CED3); }
inline juce::Colour reverseTint() { return juce::Colour(0xff9B6BFF); }
}

class ShadeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ShadeLookAndFeel();

    juce::Font logoFont(float height) const;
    juce::Font uiFont(float height, bool semibold = false) const;
    juce::Font monoFont(float height) const;

    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          const juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void drawPopupMenuBackground(juce::Graphics&, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted, bool isTicked, bool hasSubMenu,
                           const juce::String& text, const juce::String& shortcutKeyText,
                           const juce::Drawable* icon, const juce::Colour* textColour) override;
    void drawLabel(juce::Graphics&, juce::Label&) override;

    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
    juce::Font getLabelFont(juce::Label&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Label* createSliderTextBox(juce::Slider&) override;

    juce::Typeface::Ptr michroma;
    juce::Typeface::Ptr orbitron;
    juce::Typeface::Ptr interMedium;
    juce::Typeface::Ptr interSemiBold;
    juce::Typeface::Ptr mono;
};
