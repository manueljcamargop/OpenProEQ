#pragma once

#include "BiquadFilter.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

namespace openproeq::dsp
{

struct BandParameters
{
    bool enabled = false;
    bool bypassed = false;
    bool solo = false;
    FilterType type = FilterType::Bell;
    FilterSlope slope = FilterSlope::Slope12dB;
    StereoPlacement stereo = StereoPlacement::Stereo;
    double freqHz = 1000.0;
    double gainDb = 0.0;
    double q = 1.0;
};

class EQBand
{
public:
    static constexpr int kMaxStages = 4; // Up to 8th order (48 dB/oct)

    EQBand() = default;

    void prepare(double sampleRate) noexcept;
    void reset() noexcept;

    void setParameters(const BandParameters& params) noexcept;
    const BandParameters& getParameters() const noexcept { return targetParams; }

    /**
     * Processes a single stereo sample pair (L, R) in-place.
     * Handles Stereo, Left, Right, Mid, and Side routing internally.
     */
    void processSample(double& left, double& right) noexcept;

    /**
     * Processes an audio block of stereo (or mono) samples.
     */
    void processBlock(double* leftChannel, double* rightChannel, int numSamples) noexcept;

    /**
     * Evaluates the band's magnitude response in dB at a given frequency (for UI plotting).
     */
    double evaluateMagnitudeDb(double freqHz, double displaySampleRate) const noexcept;

    bool isActive() const noexcept { return targetParams.enabled && !targetParams.bypassed; }

private:
    void updateCoefficients(double freqHz, double gainDb, double q) noexcept;

    double currentSampleRate = 44100.0;
    BandParameters targetParams;

    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Multiplicative> smoothFreq;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothGain;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Multiplicative> smoothQ;

    std::array<BiquadFilter, kMaxStages> stagesL;
    std::array<BiquadFilter, kMaxStages> stagesR;
    int numActiveStages = 1;
};

} // namespace openproeq::dsp
