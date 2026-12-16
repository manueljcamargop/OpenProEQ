#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace openproeq
{

OpenProEQAudioProcessor::OpenProEQAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, &undoManager, "OpenProEQState", createParameterLayout())
{
    stateA = apvts.copyState();
    stateB = apvts.copyState();
}

juce::String OpenProEQAudioProcessor::bandParamId(int bandIndex, const juce::String& suffix)
{
    return "band_" + juce::String(bandIndex) + "_" + suffix;
}

juce::AudioProcessorValueTreeState::ParameterLayout OpenProEQAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    const juce::StringArray filterTypes {
        "Bell", "Low Shelf", "High Shelf", "Low Cut", "High Cut", "Notch", "Band Pass", "Tilt Shelf", "Flat Tilt"
    };
    const juce::StringArray slopes {
        "6 dB/oct", "12 dB/oct", "18 dB/oct", "24 dB/oct", "36 dB/oct", "48 dB/oct"
    };
    const juce::StringArray stereoModes {
        "Stereo", "Left", "Right", "Mid", "Side"
    };

    for (int i = 0; i < dsp::EQProcessor::kMaxBands; ++i)
    {
        const juce::String prefix = "Band " + juce::String(i + 1) + " ";

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(bandParamId(i, "enabled"), 1), prefix + "Enabled", false));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(bandParamId(i, "bypass"), 1), prefix + "Bypass", false));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(bandParamId(i, "solo"), 1), prefix + "Solo", false));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(bandParamId(i, "type"), 1), prefix + "Type", filterTypes, 0));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(bandParamId(i, "slope"), 1), prefix + "Slope", slopes, 1));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(bandParamId(i, "stereo"), 1), prefix + "Stereo", stereoModes, 0));

        juce::NormalisableRange<float> freqRange(10.0f, 30000.0f, 0.1f);
        freqRange.setSkewForCentre(1000.0f);
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(bandParamId(i, "freq"), 1), prefix + "Freq", freqRange, 1000.0f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(bandParamId(i, "gain"), 1), prefix + "Gain",
            juce::NormalisableRange<float>(-30.0f, 30.0f, 0.05f), 0.0f));

        juce::NormalisableRange<float> qRange(0.025f, 40.0f, 0.001f);
        qRange.setSkewForCentre(1.0f);
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(bandParamId(i, "q"), 1), prefix + "Q", qRange, 1.0f));
    }

    // Global parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("output_gain", 1), "Output Gain",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.05f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("phase_invert", 1), "Phase Invert", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("global_bypass", 1), "Bypass", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("auto_gain", 1), "Auto Gain", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("oversampling", 1), "Anti-Aliasing Oversampling",
        juce::StringArray { "1x (Off)", "2x", "4x", "8x" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("analyzer_mode", 1), "Analyzer Mode",
        juce::StringArray { "Off", "Pre", "Post", "Pre + Post" }, 3));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("analyzer_freeze", 1), "Analyzer Freeze", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("pedagogy_enabled", 1), "Pedagogical Mode", true));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("language", 1), "Language",
        juce::StringArray { "ES", "EN" }, 0));

    juce::StringArray guideNames;
    for (const auto& g : pedagogy::PedagogicalDatabase::getInstrumentGuides())
        guideNames.add(g.nameES);
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("instrument_guide", 1), "Instrument Guide", guideNames, 0));

    return { params.begin(), params.end() };
}

void OpenProEQAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    eqProcessor.prepare(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
    preAnalyzer.prepare(sampleRate);
    postAnalyzer.prepare(sampleRate);
    syncParametersToDSP();
    setLatencySamples(eqProcessor.getLatencySamples());
}

void OpenProEQAudioProcessor::releaseResources()
{
    eqProcessor.reset();
    preAnalyzer.reset();
    postAnalyzer.reset();
}

bool OpenProEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == mainOut;
}

void OpenProEQAudioProcessor::syncParametersToDSP()
{
    for (int i = 0; i < dsp::EQProcessor::kMaxBands; ++i)
    {
        dsp::BandParameters bp;
        bp.enabled  = apvts.getRawParameterValue(bandParamId(i, "enabled"))->load() > 0.5f;
        bp.bypassed = apvts.getRawParameterValue(bandParamId(i, "bypass"))->load() > 0.5f;
        bp.solo     = apvts.getRawParameterValue(bandParamId(i, "solo"))->load() > 0.5f;
        bp.type     = static_cast<dsp::FilterType>(static_cast<int>(apvts.getRawParameterValue(bandParamId(i, "type"))->load()));
        bp.slope    = static_cast<dsp::FilterSlope>(static_cast<int>(apvts.getRawParameterValue(bandParamId(i, "slope"))->load()));
        bp.stereo   = static_cast<dsp::StereoPlacement>(static_cast<int>(apvts.getRawParameterValue(bandParamId(i, "stereo"))->load()));
        bp.freqHz   = static_cast<double>(apvts.getRawParameterValue(bandParamId(i, "freq"))->load());
        bp.gainDb   = static_cast<double>(apvts.getRawParameterValue(bandParamId(i, "gain"))->load());
        bp.q        = static_cast<double>(apvts.getRawParameterValue(bandParamId(i, "q"))->load());
        eqProcessor.setBandParameters(i, bp);
    }

    dsp::GlobalEQParameters gp;
    gp.outputGainDb = static_cast<double>(apvts.getRawParameterValue("output_gain")->load());
    gp.phaseInvert  = apvts.getRawParameterValue("phase_invert")->load() > 0.5f;
    gp.globalBypass = apvts.getRawParameterValue("global_bypass")->load() > 0.5f;
    gp.autoGain     = apvts.getRawParameterValue("auto_gain")->load() > 0.5f;
    gp.oversampling = static_cast<dsp::OversamplingFactor>(static_cast<int>(apvts.getRawParameterValue("oversampling")->load()));
    eqProcessor.setGlobalParameters(gp);

    const bool frozen = apvts.getRawParameterValue("analyzer_freeze")->load() > 0.5f;
    preAnalyzer.setFrozen(frozen);
    postAnalyzer.setFrozen(frozen);
}

void OpenProEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    syncParametersToDSP();
    setLatencySamples(eqProcessor.getLatencySamples());

    const int analyzerMode = static_cast<int>(apvts.getRawParameterValue("analyzer_mode")->load());
    if (analyzerMode == 1 || analyzerMode == 3)
        preAnalyzer.pushAudioBlock(buffer);

    eqProcessor.process(buffer);

    if (analyzerMode == 2 || analyzerMode == 3)
        postAnalyzer.pushAudioBlock(buffer);

    const float rmsL = (totalNumOutputChannels > 0) ? buffer.getRMSLevel(0, 0, buffer.getNumSamples()) : 0.0f;
    const float rmsR = (totalNumOutputChannels > 1) ? buffer.getRMSLevel(1, 0, buffer.getNumSamples()) : rmsL;
    outputRmsLeft.store(rmsL, std::memory_order_relaxed);
    outputRmsRight.store(rmsR, std::memory_order_relaxed);
    outputRmsLevel.store(std::max(rmsL, rmsR), std::memory_order_relaxed);
}

int OpenProEQAudioProcessor::findFirstFreeBand() const noexcept
{
    for (int i = 0; i < dsp::EQProcessor::kMaxBands; ++i)
    {
        if (apvts.getRawParameterValue(bandParamId(i, "enabled"))->load() < 0.5f)
            return i;
    }
    return -1;
}

void OpenProEQAudioProcessor::resetBand(int bandIndex)
{
    if (bandIndex < 0 || bandIndex >= dsp::EQProcessor::kMaxBands)
        return;

    auto setParam = [&](const juce::String& suffix, float value)
    {
        if (auto* p = apvts.getParameter(bandParamId(bandIndex, suffix)))
            p->setValueNotifyingHost(p->convertTo0to1(value));
    };

    setParam("enabled", 0.0f);
    setParam("bypass", 0.0f);
    setParam("solo", 0.0f);
    setParam("type", 0.0f);
    setParam("slope", 1.0f);
    setParam("stereo", 0.0f);
    setParam("freq", 1000.0f);
    setParam("gain", 0.0f);
    setParam("q", 1.0f);

    if (selectedBandIndex == bandIndex)
        selectedBandIndex = -1;
}

void OpenProEQAudioProcessor::resetAllBands()
{
    undoManager.beginNewTransaction("Reset All Bands");
    for (int i = 0; i < dsp::EQProcessor::kMaxBands; ++i)
        resetBand(i);
}

void OpenProEQAudioProcessor::toggleABState()
{
    if (usingStateB)
    {
        stateB = apvts.copyState();
        apvts.replaceState(stateA);
        usingStateB = false;
    }
    else
    {
        stateA = apvts.copyState();
        apvts.replaceState(stateB);
        usingStateB = true;
    }
}

void OpenProEQAudioProcessor::copyActiveToOtherAB()
{
    if (usingStateB)
        stateA = apvts.copyState();
    else
        stateB = apvts.copyState();
}

pedagogy::Language OpenProEQAudioProcessor::getLanguage() const noexcept
{
    const int langIdx = static_cast<int>(apvts.getRawParameterValue("language")->load());
    return (langIdx == 1) ? pedagogy::Language::EN : pedagogy::Language::ES;
}

void OpenProEQAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void OpenProEQAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* OpenProEQAudioProcessor::createEditor()
{
    return new OpenProEQAudioProcessorEditor(*this);
}

} // namespace openproeq

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new openproeq::OpenProEQAudioProcessor();
}
