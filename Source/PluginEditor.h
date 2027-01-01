#pragma once

#include "PluginProcessor.h"
#include "ui/LookAndFeel.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

class SpectrumView : public juce::Component, private juce::Timer
{
public:
    explicit SpectrumView (SpaceinatorProcessor& proc);
    void paint (juce::Graphics& g) override;

private:
    void timerCallback() override { repaint(); }
    SpaceinatorProcessor& processor;
};

class PresetBrowser : public juce::Component
{
public:
    explicit PresetBrowser (SpaceinatorProcessor& proc);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void refresh();

    std::function<void()> onClose;

private:
    void rebuildList();
    void selectCategory (int index);

    SpaceinatorProcessor& processor;
    juce::TextButton closeButton { "CLOSE" };
    juce::OwnedArray<juce::TextButton> categoryButtons;
    juce::OwnedArray<juce::TextButton> presetButtons;
    juce::Label description;
    juce::StringArray categories;
    int selectedCategory = 0;
};

class SpaceinatorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SpaceinatorEditor (SpaceinatorProcessor&);
    ~SpaceinatorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void showPresetBrowser (bool shouldShow);

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void styleKnob (juce::Slider& s, juce::Label& label, const juce::String& text);
    void refreshSidechainBadge();

    SpaceinatorProcessor& processor;
    SpaceLookAndFeel lnf;
    SpectrumView spectrum;

    juce::ComboBox presetBox;
    juce::TextButton browseButton { "BROWSE" };
    juce::Label title, subtitle, presetDescription, sidechainBadge, latencyLabel;
    PresetBrowser presetBrowser;
    juce::Slider amount, lowCut, highCut, sharpness, attack, release, outputGain, mix;
    juce::Label amountL, lowCutL, highCutL, sharpnessL, attackL, releaseL, outputL, mixL;
    juce::ComboBox stereoMode, lookahead;
    juce::ToggleButton delta { "DELTA" };
    juce::ToggleButton eqOn { "EQ" };
    std::array<juce::Slider, space::kNumEqBands> eqSliders;
    std::array<juce::Label, space::kNumEqBands> eqLabels;

    std::unique_ptr<SliderAttachment> amountA, lowA, highA, sharpA, attackA, releaseA, outA, mixA;
    std::unique_ptr<ComboAttachment> stereoA, lookA;
    std::unique_ptr<ButtonAttachment> deltaA, eqOnA;
    std::array<std::unique_ptr<SliderAttachment>, space::kNumEqBands> eqA;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpaceinatorEditor)
};
