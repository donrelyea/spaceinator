#include "PluginEditor.h"

namespace
{
float xForHz (float hz, float x, float w)
{
    const float t = std::log (juce::jlimit (20.0f, 20000.0f, hz) / 20.0f) / std::log (1000.0f);
    return x + t * w;
}
} // namespace

SpectrumView::SpectrumView (SpaceinatorProcessor& proc)
    : processor (proc)
{
    startTimerHz (30);
}

void SpectrumView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (SpaceLookAndFeel::panel());
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (SpaceLookAndFeel::line());
    g.drawRoundedRectangle (r.reduced (0.6f), 10.0f, 1.2f);

    auto plot = r.reduced (12.0f, 18.0f);
    plot.removeFromBottom (14.0f);

    g.setColour (SpaceLookAndFeel::line().withAlpha (0.7f));
    for (float hz : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        const float x = xForHz (hz, plot.getX(), plot.getWidth());
        g.drawVerticalLine (juce::roundToInt (x), plot.getY(), plot.getBottom());
    }

    const auto frame = processor.getDisplayFrame();
    auto makePath = [&] (const std::array<float, space::kNumDisplayBins>& data, bool invert) -> juce::Path
    {
        juce::Path p;
        for (int i = 0; i < space::kNumDisplayBins; ++i)
        {
            const float t = static_cast<float> (i) / static_cast<float> (space::kNumDisplayBins - 1);
            const float x = plot.getX() + t * plot.getWidth();
            const float v = juce::jlimit (0.0f, 1.0f, data[static_cast<size_t> (i)]);
            const float y = invert ? plot.getY() + v * plot.getHeight()
                                   : plot.getBottom() - v * plot.getHeight();
            if (i == 0)
                p.startNewSubPath (x, y);
            else
                p.lineTo (x, y);
        }
        return p;
    };

    juce::Path scFill = makePath (frame.sidechain, false);
    scFill.lineTo (plot.getRight(), plot.getBottom());
    scFill.lineTo (plot.getX(), plot.getBottom());
    scFill.closeSubPath();
    g.setColour (SpaceLookAndFeel::coral().withAlpha (0.28f));
    g.fillPath (scFill);
    g.setColour (SpaceLookAndFeel::coral());
    g.strokePath (makePath (frame.sidechain, false), juce::PathStrokeType (1.6f));

    g.setColour (SpaceLookAndFeel::cyan());
    g.strokePath (makePath (frame.track, false), juce::PathStrokeType (1.8f));

    g.setColour (SpaceLookAndFeel::magenta());
    g.strokePath (makePath (frame.reduction, true), juce::PathStrokeType (2.2f));

    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.setColour (SpaceLookAndFeel::muted());
    g.drawText ("20", juce::Rectangle<float> (plot.getX(), plot.getBottom() + 1.0f, 28.0f, 12.0f), juce::Justification::left);
    g.drawText ("1k", juce::Rectangle<float> (xForHz (1000.0f, plot.getX(), plot.getWidth()) - 10.0f, plot.getBottom() + 1.0f, 28.0f, 12.0f), juce::Justification::centred);
    g.drawText ("20k", juce::Rectangle<float> (plot.getRight() - 28.0f, plot.getBottom() + 1.0f, 28.0f, 12.0f), juce::Justification::right);

    g.setColour (SpaceLookAndFeel::coral());
    g.fillEllipse (plot.getX(), r.getY() + 6.0f, 8.0f, 8.0f);
    g.setColour (SpaceLookAndFeel::text());
    g.drawText ("Sidechain", juce::Rectangle<float> (plot.getX() + 12.0f, r.getY() + 3.0f, 70.0f, 14.0f), juce::Justification::centredLeft);
    g.setColour (SpaceLookAndFeel::cyan());
    g.fillEllipse (plot.getX() + 90.0f, r.getY() + 6.0f, 8.0f, 8.0f);
    g.setColour (SpaceLookAndFeel::text());
    g.drawText ("Track", juce::Rectangle<float> (plot.getX() + 102.0f, r.getY() + 3.0f, 50.0f, 14.0f), juce::Justification::centredLeft);
    g.setColour (SpaceLookAndFeel::magenta());
    g.fillEllipse (plot.getX() + 156.0f, r.getY() + 6.0f, 8.0f, 8.0f);
    g.setColour (SpaceLookAndFeel::text());
    g.drawText ("Reduction", juce::Rectangle<float> (plot.getX() + 168.0f, r.getY() + 3.0f, 80.0f, 14.0f), juce::Justification::centredLeft);

    g.setColour (SpaceLookAndFeel::warn());
    g.drawText (juce::String (frame.maxReductionDb, 1) + " dB",
                juce::Rectangle<float> (plot.getRight() - 70.0f, r.getY() + 3.0f, 70.0f, 14.0f),
                juce::Justification::centredRight);
}

SpaceinatorEditor::SpaceinatorEditor (SpaceinatorProcessor& p)
    : AudioProcessorEditor (&p), processor (p), spectrum (p), presetBrowser (p)
{
    setLookAndFeel (&lnf);
    setSize (1120, 780);
    setResizable (false, false);

    title.setText ("SPACEINATOR", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (26.0f, juce::Font::bold)));
    title.setColour (juce::Label::textColourId, SpaceLookAndFeel::mint());
    addAndMakeVisible (title);

    subtitle.setText ("Frequency-specific sidechain space-making", juce::dontSendNotification);
    subtitle.setColour (juce::Label::textColourId, SpaceLookAndFeel::muted());
    addAndMakeVisible (subtitle);

    sidechainBadge.setJustificationType (juce::Justification::centred);
    sidechainBadge.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    addAndMakeVisible (sidechainBadge);

    latencyLabel.setJustificationType (juce::Justification::centredRight);
    latencyLabel.setColour (juce::Label::textColourId, SpaceLookAndFeel::muted());
    addAndMakeVisible (latencyLabel);

    presetBox.setTextWhenNothingSelected ("Presets");
    const auto& presets = space::getFactoryPresets();
    juce::String lastCat;
    for (int i = 0; i < static_cast<int> (presets.size()); ++i)
    {
        const auto cat = juce::String (presets[static_cast<size_t> (i)].category);
        if (cat != lastCat)
        {
            presetBox.addSectionHeading (cat);
            lastCat = cat;
        }
        presetBox.addItem (presets[static_cast<size_t> (i)].name, i + 1);
    }
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0)
        {
            processor.setCurrentProgram (id - 1);
            presetDescription.setText (processor.getCurrentPresetDescription(), juce::dontSendNotification);
            presetBrowser.refresh();
        }
    };
    addAndMakeVisible (presetBox);

    browseButton.onClick = [this] { showPresetBrowser (! presetBrowser.isVisible()); };
    addAndMakeVisible (browseButton);

    presetDescription.setColour (juce::Label::textColourId, SpaceLookAndFeel::muted());
    presetDescription.setText (processor.getCurrentPresetDescription(), juce::dontSendNotification);
    addAndMakeVisible (presetDescription);

    presetBrowser.onClose = [this] { showPresetBrowser (false); };
    addChildComponent (presetBrowser);
    addAndMakeVisible (spectrum);

    styleKnob (amount, amountL, "Amount");
    styleKnob (lowCut, lowCutL, "Low Cut");
    styleKnob (highCut, highCutL, "High Cut");
    styleKnob (sharpness, sharpnessL, "Sharpness");
    styleKnob (attack, attackL, "Attack");
    styleKnob (release, releaseL, "Release");
    styleKnob (outputGain, outputL, "Output");
    styleKnob (mix, mixL, "Mix");

    stereoMode.addItemList ({ "Stereo", "Mid/Side", "Mid Only", "Side Only" }, 1);
    lookahead.addItemList ({ "Zero Latency", "Quality" }, 1);
    addAndMakeVisible (stereoMode);
    addAndMakeVisible (lookahead);
    addAndMakeVisible (delta);
    addAndMakeVisible (eqOn);

    for (int i = 0; i < space::kNumEqBands; ++i)
    {
        auto& s = eqSliders[static_cast<size_t> (i)];
        s.setSliderStyle (juce::Slider::LinearVertical);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 52, 16);
        addAndMakeVisible (s);
        eqLabels[static_cast<size_t> (i)].setText (space::kEqBandLabels[static_cast<size_t> (i)], juce::dontSendNotification);
        eqLabels[static_cast<size_t> (i)].setJustificationType (juce::Justification::centred);
        eqLabels[static_cast<size_t> (i)].setColour (juce::Label::textColourId, SpaceLookAndFeel::muted());
        addAndMakeVisible (eqLabels[static_cast<size_t> (i)]);
        eqA[static_cast<size_t> (i)] = std::make_unique<SliderAttachment> (processor.apvts, space::kEqBandIds[static_cast<size_t> (i)], s);
    }

    amountA = std::make_unique<SliderAttachment> (processor.apvts, space::ParameterIds::amount, amount);
    lowA = std::make_unique<SliderAttachment> (processor.apvts, space::ParameterIds::lowCut, lowCut);
    highA = std::make_unique<SliderAttachment> (processor.apvts, space::ParameterIds::highCut, highCut);
    sharpA = std::make_unique<SliderAttachment> (processor.apvts, space::ParameterIds::sharpness, sharpness);
    attackA = std::make_unique<SliderAttachment> (processor.apvts, space::ParameterIds::attack, attack);
    releaseA = std::make_unique<SliderAttachment> (processor.apvts, space::ParameterIds::release, release);
    outA = std::make_unique<SliderAttachment> (processor.apvts, space::ParameterIds::outputGain, outputGain);
    mixA = std::make_unique<SliderAttachment> (processor.apvts, space::ParameterIds::mix, mix);
    stereoA = std::make_unique<ComboAttachment> (processor.apvts, space::ParameterIds::stereoMode, stereoMode);
    lookA = std::make_unique<ComboAttachment> (processor.apvts, space::ParameterIds::lookahead, lookahead);
    deltaA = std::make_unique<ButtonAttachment> (processor.apvts, space::ParameterIds::delta, delta);
    eqOnA = std::make_unique<ButtonAttachment> (processor.apvts, space::ParameterIds::eqOn, eqOn);

    refreshSidechainBadge();
}

SpaceinatorEditor::~SpaceinatorEditor()
{
    setLookAndFeel (nullptr);
}

void SpaceinatorEditor::styleKnob (juce::Slider& s, juce::Label& label, const juce::String& text)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 16);
    addAndMakeVisible (s);
    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, SpaceLookAndFeel::muted());
    addAndMakeVisible (label);
}

void SpaceinatorEditor::refreshSidechainBadge()
{
    const bool ext = processor.isSidechainConnected();
    sidechainBadge.setText (ext ? "SIDECHAIN  EXTERNAL" : "SIDECHAIN  INTERNAL", juce::dontSendNotification);
    sidechainBadge.setColour (juce::Label::backgroundColourId, ext ? SpaceLookAndFeel::mint().withAlpha (0.18f)
                                                                   : SpaceLookAndFeel::warn().withAlpha (0.18f));
    sidechainBadge.setColour (juce::Label::textColourId, ext ? SpaceLookAndFeel::mint() : SpaceLookAndFeel::warn());
    const int lat = processor.getLatencySamples();
    latencyLabel.setText (lat <= 0 ? "Latency  0 samples" : ("Latency  " + juce::String (lat) + " samples"),
                          juce::dontSendNotification);
}

void SpaceinatorEditor::paint (juce::Graphics& g)
{
    g.fillAll (SpaceLookAndFeel::bg());
    refreshSidechainBadge();

    auto eqArea = juce::Rectangle<int> (24, 548, getWidth() - 48, 132);
    g.setColour (SpaceLookAndFeel::panel());
    g.fillRoundedRectangle (eqArea.toFloat(), 10.0f);
    g.setColour (SpaceLookAndFeel::muted());
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText ("GRAPHIC EQ", eqArea.removeFromTop (18).reduced (12, 0), juce::Justification::centredLeft);
}

void SpaceinatorEditor::showPresetBrowser (bool shouldShow)
{
    presetBrowser.setVisible (shouldShow);
    if (shouldShow)
    {
        presetBrowser.refresh();
        presetBrowser.toFront (true);
    }
    else
    {
        presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
        presetDescription.setText (processor.getCurrentPresetDescription(), juce::dontSendNotification);
    }
}

void SpaceinatorEditor::resized()
{
    title.setBounds (24, 12, 220, 26);
    subtitle.setBounds (24, 36, 250, 16);
    presetBox.setBounds (280, 14, 360, 26);
    browseButton.setBounds (648, 14, 84, 26);
    sidechainBadge.setBounds (740, 14, 190, 26);
    latencyLabel.setBounds (936, 14, 160, 26);
    presetDescription.setBounds (280, 42, 816, 18);
    presetBrowser.setBounds (getLocalBounds());

    spectrum.setBounds (24, 76, getWidth() - 48, 250);

    const int knobY = 340;
    const int knobW = 100;
    juce::Slider* knobs[] = { &amount, &lowCut, &highCut, &sharpness, &attack, &release, &outputGain, &mix };
    juce::Label* labels[] = { &amountL, &lowCutL, &highCutL, &sharpnessL, &attackL, &releaseL, &outputL, &mixL };
    for (int i = 0; i < 8; ++i)
    {
        const int x = 24 + i * 108;
        labels[i]->setBounds (x, knobY, knobW, 16);
        knobs[i]->setBounds (x, knobY + 16, knobW, 96);
    }

    stereoMode.setBounds (24, 500, 150, 28);
    lookahead.setBounds (184, 500, 150, 28);
    delta.setBounds (344, 500, 90, 28);
    eqOn.setBounds (444, 500, 70, 28);

    const int eqY = 568;
    const int eqW = (getWidth() - 80) / space::kNumEqBands;
    for (int i = 0; i < space::kNumEqBands; ++i)
    {
        const int x = 40 + i * eqW;
        eqSliders[static_cast<size_t> (i)].setBounds (x, eqY, eqW - 8, 86);
        eqLabels[static_cast<size_t> (i)].setBounds (x, eqY + 86, eqW - 8, 16);
    }

    presetBrowser.setBounds (getLocalBounds());
}


PresetBrowser::PresetBrowser (SpaceinatorProcessor& proc)
    : processor (proc)
{
    closeButton.onClick = [this]
    {
        if (onClose)
            onClose();
    };
    addAndMakeVisible (closeButton);
    description.setColour (juce::Label::textColourId, SpaceLookAndFeel::text());
    description.setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (description);

    const auto& presets = space::getFactoryPresets();
    for (const auto& preset : presets)
    {
        const auto cat = juce::String (preset.category);
        if (! categories.contains (cat))
            categories.add (cat);
    }

    for (int i = 0; i < categories.size(); ++i)
    {
        auto* button = categoryButtons.add (new juce::TextButton (categories[i]));
        button->setClickingTogglesState (true);
        button->setRadioGroupId (1001);
        button->onClick = [this, i] { selectCategory (i); };
        addAndMakeVisible (button);
    }

    selectCategory (0);
}

void PresetBrowser::refresh()
{
    const auto current = processor.getCurrentPresetName();
    const auto& presets = space::getFactoryPresets();
    for (int i = 0; i < static_cast<int> (presets.size()); ++i)
    {
        if (current == presets[static_cast<size_t> (i)].name)
        {
            const int cat = categories.indexOf (presets[static_cast<size_t> (i)].category);
            if (cat >= 0)
                selectCategory (cat);
            break;
        }
    }
    description.setText (processor.getCurrentPresetDescription(), juce::dontSendNotification);
}

void PresetBrowser::selectCategory (int index)
{
    selectedCategory = juce::jlimit (0, juce::jmax (0, categories.size() - 1), index);
    for (int i = 0; i < categoryButtons.size(); ++i)
        categoryButtons[i]->setToggleState (i == selectedCategory, juce::dontSendNotification);
    rebuildList();
    resized();
}

void PresetBrowser::rebuildList()
{
    presetButtons.clear();
    const auto& presets = space::getFactoryPresets();
    const auto category = categories[selectedCategory];
    for (int i = 0; i < static_cast<int> (presets.size()); ++i)
    {
        if (category != presets[static_cast<size_t> (i)].category)
            continue;

        auto* button = presetButtons.add (new juce::TextButton (presets[static_cast<size_t> (i)].name));
        const bool current = processor.getCurrentProgram() == i;
        button->setToggleState (current, juce::dontSendNotification);
        button->onClick = [this, i]
        {
            processor.setCurrentProgram (i);
            description.setText (processor.getCurrentPresetDescription(), juce::dontSendNotification);
            rebuildList();
            resized();
        };
        addAndMakeVisible (button);
    }
}

void PresetBrowser::paint (juce::Graphics& g)
{
    g.fillAll (SpaceLookAndFeel::bg().withAlpha (0.96f));
    auto panel = getLocalBounds().reduced (36).toFloat();
    g.setColour (SpaceLookAndFeel::panel());
    g.fillRoundedRectangle (panel, 12.0f);
    g.setColour (SpaceLookAndFeel::line());
    g.drawRoundedRectangle (panel, 12.0f, 1.2f);

    g.setColour (SpaceLookAndFeel::mint());
    g.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
    g.drawText ("PRESET BROWSER", getLocalBounds().reduced (56, 48).removeFromTop (28), juce::Justification::centredLeft);

    g.setColour (SpaceLookAndFeel::muted());
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText ("KEY SOURCE", juce::Rectangle<int> (64, 92, 180, 18), juce::Justification::centredLeft);
    g.drawText ("PRESETS", juce::Rectangle<int> (260, 92, 180, 18), juce::Justification::centredLeft);
}

void PresetBrowser::resized()
{
    closeButton.setBounds (getWidth() - 140, 52, 80, 26);

    int y = 116;
    for (auto* button : categoryButtons)
    {
        button->setBounds (64, y, 176, 28);
        y += 34;
    }

    y = 116;
    for (auto* button : presetButtons)
    {
        button->setBounds (260, y, getWidth() - 340, 26);
        y += 30;
    }

    description.setBounds (64, getHeight() - 110, getWidth() - 128, 52);
}
