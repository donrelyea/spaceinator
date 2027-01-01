#include "PluginProcessor.h"
#include "PluginEditor.h"

SpaceinatorProcessor::SpaceinatorProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Spaceinator", space::createParameterLayout())
{
    cacheParameterPointers();
}

void SpaceinatorProcessor::cacheParameterPointers()
{
    amountParam = apvts.getRawParameterValue (space::ParameterIds::amount);
    lowCutParam = apvts.getRawParameterValue (space::ParameterIds::lowCut);
    highCutParam = apvts.getRawParameterValue (space::ParameterIds::highCut);
    sharpnessParam = apvts.getRawParameterValue (space::ParameterIds::sharpness);
    attackParam = apvts.getRawParameterValue (space::ParameterIds::attack);
    releaseParam = apvts.getRawParameterValue (space::ParameterIds::release);
    stereoModeParam = apvts.getRawParameterValue (space::ParameterIds::stereoMode);
    lookaheadParam = apvts.getRawParameterValue (space::ParameterIds::lookahead);
    outputGainParam = apvts.getRawParameterValue (space::ParameterIds::outputGain);
    mixParam = apvts.getRawParameterValue (space::ParameterIds::mix);
    deltaParam = apvts.getRawParameterValue (space::ParameterIds::delta);
    eqOnParam = apvts.getRawParameterValue (space::ParameterIds::eqOn);
    for (int i = 0; i < space::kNumEqBands; ++i)
        eqParams[static_cast<size_t> (i)] = apvts.getRawParameterValue (space::kEqBandIds[static_cast<size_t> (i)]);
}

void SpaceinatorProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    updateLatencyFromParams();
}

void SpaceinatorProcessor::releaseResources()
{
    engine.reset();
}

bool SpaceinatorProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    const auto& in = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    if (in != out)
        return false;

    if (layouts.inputBuses.size() > 1)
    {
        const auto& sc = layouts.getChannelSet (true, 1);
        if (! sc.isDisabled()
            && sc != juce::AudioChannelSet::mono()
            && sc != juce::AudioChannelSet::stereo())
            return false;
    }
    return true;
}

space::EngineParams SpaceinatorProcessor::readParams() const
{
    auto load = [] (std::atomic<float>* v) -> float { return v != nullptr ? v->load() : 0.0f; };
    space::EngineParams p;
    p.amount = load (amountParam) * 0.01f;
    p.lowCutHz = load (lowCutParam);
    p.highCutHz = load (highCutParam);
    p.sharpness = load (sharpnessParam) * 0.01f;
    p.attackMs = load (attackParam);
    p.releaseMs = load (releaseParam);
    p.stereoMode = juce::roundToInt (load (stereoModeParam));
    p.lookaheadMode = juce::roundToInt (load (lookaheadParam));
    p.outputGainDb = load (outputGainParam);
    p.mix = load (mixParam) * 0.01f;
    p.delta = load (deltaParam) >= 0.5f;
    p.eqOn = load (eqOnParam) >= 0.5f;
    for (int i = 0; i < space::kNumEqBands; ++i)
        p.eqDb[static_cast<size_t> (i)] = load (eqParams[static_cast<size_t> (i)]);
    if (p.lowCutHz > p.highCutHz)
        std::swap (p.lowCutHz, p.highCutHz);
    return p;
}

void SpaceinatorProcessor::updateLatencyFromParams()
{
    const int mode = lookaheadParam != nullptr ? juce::roundToInt (lookaheadParam->load()) : 0;
    const int latency = engine.computeLatencySamples (mode);
    if (latency != getLatencySamples() || mode != lastLookahead)
    {
        setLatencySamples (latency);
        lastLookahead = mode;
    }
}

void SpaceinatorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (midi);
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    auto main = getBusBuffer (buffer, true, 0);
    const int mainCh = main.getNumChannels();

    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, numSamples);

    juce::AudioBuffer<float> sidechain;
    bool connected = false;
    if (getBusCount (true) > 1)
    {
        if (auto* bus = getBus (true, 1))
        {
            if (bus->isEnabled() && bus->getNumberOfChannels() > 0)
            {
                sidechain = getBusBuffer (buffer, true, 1);
                connected = sidechain.getNumChannels() > 0 && sidechain.getNumSamples() == numSamples;
            }
        }
    }
    sidechainConnected.store (connected);

    auto params = readParams();
    updateLatencyFromParams();

    engine.process (main, connected ? &sidechain : nullptr, connected, params);

    if (mainCh == 1 && buffer.getNumChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, numSamples);
}

juce::AudioProcessorEditor* SpaceinatorProcessor::createEditor()
{
    return new SpaceinatorEditor (*this);
}

int SpaceinatorProcessor::getNumPrograms()
{
    return static_cast<int> (space::getFactoryPresets().size());
}

void SpaceinatorProcessor::setCurrentProgram (int index)
{
    loadFactoryPreset (index);
}

const juce::String SpaceinatorProcessor::getProgramName (int index)
{
    const auto& presets = space::getFactoryPresets();
    if (juce::isPositiveAndBelow (index, static_cast<int> (presets.size())))
        return presets[static_cast<size_t> (index)].name;
    return {};
}

juce::String SpaceinatorProcessor::getCurrentPresetDescription() const
{
    const auto& presets = space::getFactoryPresets();
    if (juce::isPositiveAndBelow (currentProgram, static_cast<int> (presets.size())))
        return presets[static_cast<size_t> (currentProgram)].description;
    return {};
}

void SpaceinatorProcessor::loadFactoryPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, getNumPrograms()))
        return;
    currentProgram = index;
    currentPresetName = space::getFactoryPresets()[static_cast<size_t> (index)].name;
    space::applyFactoryPreset (apvts, index);
}

void SpaceinatorProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("currentProgram", currentProgram, nullptr);
    state.setProperty ("presetName", currentPresetName, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SpaceinatorProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.isValid())
        {
            currentProgram = static_cast<int> (tree.getProperty ("currentProgram", 0));
            currentPresetName = tree.getProperty ("presetName", "Init").toString();
            apvts.replaceState (tree);
        }
    }
}

#if ! SPACE_TESTS
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SpaceinatorProcessor();
}
#endif
