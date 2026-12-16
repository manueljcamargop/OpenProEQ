#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/EQProcessor.h"
#include "DSP/SpectrumAnalyzer.h"
#include "Pedagogy/PedagogicalDatabase.h"

namespace openproeq
{

class OpenProEQAudioProcessor : public juce::AudioProcessor
{
public:
    OpenProEQAudioProcessor();
    ~OpenProEQAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    using juce::AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    juce::UndoManager& getUndoManager() noexcept { return undoManager; }

    dsp::EQProcessor& getEQProcessor() noexcept { return eqProcessor; }
    const dsp::EQProcessor& getEQProcessor() const noexcept { return eqProcessor; }

    dsp::SpectrumAnalyzer& getPreAnalyzer() noexcept { return preAnalyzer; }
    dsp::SpectrumAnalyzer& getPostAnalyzer() noexcept { return postAnalyzer; }
    float getOutputRmsLevel() const noexcept { return outputRmsLevel.load(std::memory_order_relaxed); }
    float getOutputRmsLeft() const noexcept { return outputRmsLeft.load(std::memory_order_relaxed); }
    float getOutputRmsRight() const noexcept { return outputRmsRight.load(std::memory_order_relaxed); }

    // Band helpers
    static juce::String bandParamId(int bandIndex, const juce::String& suffix);
    int findFirstFreeBand() const noexcept;
    void resetBand(int bandIndex);
    void resetAllBands();

    // A/B state comparison
    void toggleABState();
    void copyActiveToOtherAB();
    bool isUsingStateB() const noexcept { return usingStateB; }

    // UI selection state
    int getSelectedBand() const noexcept { return selectedBandIndex; }
    void setSelectedBand(int idx) noexcept { selectedBandIndex = idx; }

    pedagogy::Language getLanguage() const noexcept;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void syncParametersToDSP();

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;

    dsp::EQProcessor eqProcessor;
    dsp::SpectrumAnalyzer preAnalyzer;
    dsp::SpectrumAnalyzer postAnalyzer;

    juce::ValueTree stateA;
    juce::ValueTree stateB;
    bool usingStateB = false;

    int selectedBandIndex = -1;
    std::atomic<float> outputRmsLevel { 0.0f };
    std::atomic<float> outputRmsLeft  { 0.0f };
    std::atomic<float> outputRmsRight { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OpenProEQAudioProcessor)
};

} // namespace openproeq
