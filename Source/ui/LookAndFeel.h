#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class SpaceLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SpaceLookAndFeel();

    static juce::Colour bg()       { return juce::Colour (0xff0b1220); }
    static juce::Colour panel()    { return juce::Colour (0xff141c2c); }
    static juce::Colour panelAlt() { return juce::Colour (0xff1b2638); }
    static juce::Colour line()     { return juce::Colour (0xff2b3b52); }
    static juce::Colour mint()     { return juce::Colour (0xff5ef0c8); }
    static juce::Colour cyan()     { return juce::Colour (0xff4ec4e0); }
    static juce::Colour coral()    { return juce::Colour (0xffff7a59); }
    static juce::Colour magenta()  { return juce::Colour (0xffe056a0); }
    static juce::Colour text()     { return juce::Colour (0xffe8eef6); }
    static juce::Colour muted()    { return juce::Colour (0xff8b9bb0); }
    static juce::Colour warn()     { return juce::Colour (0xffffc857); }

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getLabelFont (juce::Label&) override;
    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
};
