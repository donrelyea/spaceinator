#include "LookAndFeel.h"

SpaceLookAndFeel::SpaceLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, bg());
    setColour (juce::Label::textColourId, text());
    setColour (juce::Slider::textBoxTextColourId, text());
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, panelAlt());
    setColour (juce::ComboBox::outlineColourId, line());
    setColour (juce::ComboBox::textColourId, text());
    setColour (juce::PopupMenu::backgroundColourId, panel());
    setColour (juce::PopupMenu::textColourId, text());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, mint().withAlpha (0.25f));
    setColour (juce::TextButton::buttonColourId, panelAlt());
    setColour (juce::TextButton::textColourOffId, text());
    setColour (juce::ToggleButton::textColourId, text());
}

void SpaceLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                          static_cast<float> (width), static_cast<float> (height)).reduced (6.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour (panelAlt());
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (line());
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.4f);

    juce::Path arc;
    arc.addCentredArc (centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f,
                       rotaryStartAngle, angle, true);
    g.setColour (slider.isEnabled() ? mint() : muted());
    g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path needle;
    needle.addRoundedRectangle (-1.4f, -radius + 8.0f, 2.8f, radius * 0.42f, 1.2f);
    g.setColour (text());
    g.fillPath (needle, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

void SpaceLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float, float,
                                         const juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style == juce::Slider::LinearVertical)
    {
        const float cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
        g.setColour (panelAlt());
        g.fillRoundedRectangle (cx - 3.0f, static_cast<float> (y) + 4.0f, 6.0f, static_cast<float> (height) - 8.0f, 3.0f);
        g.setColour (mint().withAlpha (0.85f));
        g.fillRoundedRectangle (cx - 3.0f, sliderPos, 6.0f, static_cast<float> (y + height) - sliderPos - 4.0f, 3.0f);
        g.setColour (text());
        g.fillRoundedRectangle (cx - 8.0f, sliderPos - 5.0f, 16.0f, 10.0f, 3.0f);
        juce::ignoreUnused (slider);
        return;
    }
    LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, 0, 0, style, slider);
}

void SpaceLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                     int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, static_cast<float> (width), static_cast<float> (height));
    g.setColour (panelAlt());
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (box.hasKeyboardFocus (false) ? mint() : line());
    g.drawRoundedRectangle (r.reduced (0.6f), 6.0f, 1.2f);
    juce::Path p;
    const float cx = static_cast<float> (width) - 14.0f;
    const float cy = static_cast<float> (height) * 0.5f;
    p.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.5f);
    g.setColour (muted());
    g.fillPath (p);
}

void SpaceLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 24, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void SpaceLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                             bool highlighted, bool down)
{
    auto r = button.getLocalBounds().toFloat().reduced (0.5f);
    auto fill = down ? mint().withAlpha (0.28f) : (highlighted ? panelAlt().brighter (0.08f) : panelAlt());
    g.setColour (fill);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (button.getToggleState() ? mint() : line());
    g.drawRoundedRectangle (r, 6.0f, 1.2f);
}

void SpaceLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                         bool highlighted, bool down)
{
    auto r = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = button.getToggleState();
    auto fill = on ? magenta().withAlpha (0.28f) : panelAlt();
    if (highlighted || down)
        fill = fill.brighter (0.08f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (on ? magenta() : line());
    g.drawRoundedRectangle (r, 6.0f, 1.2f);
    g.setColour (on ? text() : muted());
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
}

juce::Font SpaceLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (13.0f));
}

juce::Font SpaceLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (12.0f));
}

void SpaceLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (panel());
    g.setColour (line());
    g.drawRect (0, 0, width, height);
}
