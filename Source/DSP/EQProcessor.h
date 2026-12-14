#pragma once

#include "EQBand.h"
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <memory>

namespace openproeq::dsp
{

struct GlobalEQParameters
{
    double outputGainDb = 0.0;
    bool phaseInvert = false;
    bool globalBypass = false;
    bool autoGain = false;
    OversamplingFactor oversampling = OversamplingFactor::x2; // 2x anti-aliasing ON by default
};

/**
 * Main 24-band EQ processor with selectable 1x/2x/4x/8x polyphase IIR oversampling
 * (anti-aliasing + cramping-free high-frequency response), Solo band auditioning,
 * Auto-Gain, Phase Invert, and 64-bit internal processing.
 */
class EQProcessor
{
public:
    static constexpr int kMaxBands = 24;

    EQProcessor() = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels);
    void reset() noexcept;

    void setBandParameters(int bandIndex, const BandParameters& params) noexcept;
    const BandParameters& getBandParameters(int bandIndex) const noexcept;

    void setGlobalParameters(const GlobalEQParameters& params) noexcept;
    const GlobalEQParameters& getGlobalParameters() const noexcept { return globalParams; }

    void process(juce::AudioBuffer<float>& buffer) noexcept;

    double evaluateTotalMagnitudeDb(double freqHz) const noexcept;
    double evaluateBandMagnitudeDb(int bandIndex, double freqHz) const noexcept;

    double getSampleRate() const noexcept { return baseSampleRate; }
    double getEffectiveSampleRate() const noexcept;
    int getLatencySamples() const noexcept;

private:
    void prepareBandsForCurrentRate() noexcept;
    int getOversamplingMultiplier(OversamplingFactor factor) const noexcept;

    double baseSampleRate = 44100.0;
    int currentMaxBlockSize = 512;
    int currentNumChannels = 2;

    GlobalEQParameters globalParams;
    std::array<EQBand, kMaxBands> bands;
    std::array<BandParameters, kMaxBands> cachedBandParams;

    // Dedicated audition bandpass filter for Band Solo mode
    EQBand soloAuditionBand;

    // Oversamplers for 2x (factor 1), 4x (factor 2), 8x (factor 3)
    std::unique_ptr<juce::dsp::Oversampling<double>> oversampler2x;
    std::unique_ptr<juce::dsp::Oversampling<double>> oversampler4x;
    std::unique_ptr<juce::dsp::Oversampling<double>> oversampler8x;

    juce::AudioBuffer<double> doubleBuffer;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothOutputGain;
    double autoGainEnvelope = 1.0;
};

} // namespace openproeq::dsp
