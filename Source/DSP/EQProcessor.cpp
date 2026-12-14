#include "EQProcessor.h"
#include <cmath>
#include <algorithm>

namespace openproeq::dsp
{

void EQProcessor::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    baseSampleRate = std::max(8000.0, sampleRate);
    currentMaxBlockSize = std::max(1, maxBlockSize);
    currentNumChannels = std::clamp(numChannels, 1, 2);

    const auto osFilter = juce::dsp::Oversampling<double>::filterHalfBandPolyphaseIIR;
    oversampler2x = std::make_unique<juce::dsp::Oversampling<double>>(
        static_cast<size_t>(currentNumChannels), 1, osFilter, true);
    oversampler4x = std::make_unique<juce::dsp::Oversampling<double>>(
        static_cast<size_t>(currentNumChannels), 2, osFilter, true);
    oversampler8x = std::make_unique<juce::dsp::Oversampling<double>>(
        static_cast<size_t>(currentNumChannels), 3, osFilter, true);

    oversampler2x->initProcessing(static_cast<size_t>(currentMaxBlockSize));
    oversampler4x->initProcessing(static_cast<size_t>(currentMaxBlockSize));
    oversampler8x->initProcessing(static_cast<size_t>(currentMaxBlockSize));

    doubleBuffer.setSize(currentNumChannels, currentMaxBlockSize, false, true, true);

    smoothOutputGain.reset(baseSampleRate, 0.015);
    smoothOutputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(globalParams.outputGainDb));
    autoGainEnvelope = 1.0;

    prepareBandsForCurrentRate();
}

void EQProcessor::reset() noexcept
{
    for (auto& b : bands)
        b.reset();
    soloAuditionBand.reset();
    if (oversampler2x) oversampler2x->reset();
    if (oversampler4x) oversampler4x->reset();
    if (oversampler8x) oversampler8x->reset();
    autoGainEnvelope = 1.0;
}

int EQProcessor::getOversamplingMultiplier(OversamplingFactor factor) const noexcept
{
    switch (factor)
    {
        case OversamplingFactor::x2: return 2;
        case OversamplingFactor::x4: return 4;
        case OversamplingFactor::x8: return 8;
        case OversamplingFactor::x1:
        default:                     return 1;
    }
}

double EQProcessor::getEffectiveSampleRate() const noexcept
{
    return baseSampleRate * static_cast<double>(getOversamplingMultiplier(globalParams.oversampling));
}

int EQProcessor::getLatencySamples() const noexcept
{
    switch (globalParams.oversampling)
    {
        case OversamplingFactor::x2:
            return oversampler2x ? static_cast<int>(std::round(oversampler2x->getLatencyInSamples())) : 0;
        case OversamplingFactor::x4:
            return oversampler4x ? static_cast<int>(std::round(oversampler4x->getLatencyInSamples())) : 0;
        case OversamplingFactor::x8:
            return oversampler8x ? static_cast<int>(std::round(oversampler8x->getLatencyInSamples())) : 0;
        case OversamplingFactor::x1:
        default:
            return 0;
    }
}

void EQProcessor::prepareBandsForCurrentRate() noexcept
{
    const double effRate = getEffectiveSampleRate();
    for (int i = 0; i < kMaxBands; ++i)
    {
        bands[static_cast<size_t>(i)].prepare(effRate);
        bands[static_cast<size_t>(i)].setParameters(cachedBandParams[static_cast<size_t>(i)]);
    }
    soloAuditionBand.prepare(effRate);
}

void EQProcessor::setBandParameters(int bandIndex, const BandParameters& params) noexcept
{
    if (bandIndex < 0 || bandIndex >= kMaxBands)
        return;

    cachedBandParams[static_cast<size_t>(bandIndex)] = params;
    bands[static_cast<size_t>(bandIndex)].setParameters(params);
}

const BandParameters& EQProcessor::getBandParameters(int bandIndex) const noexcept
{
    jassert(bandIndex >= 0 && bandIndex < kMaxBands);
    return cachedBandParams[static_cast<size_t>(std::clamp(bandIndex, 0, kMaxBands - 1))];
}

void EQProcessor::setGlobalParameters(const GlobalEQParameters& params) noexcept
{
    const bool osChanged = (params.oversampling != globalParams.oversampling);
    globalParams = params;
    smoothOutputGain.setTargetValue(juce::Decibels::decibelsToGain(std::clamp(params.outputGainDb, -24.0, 24.0)));

    if (osChanged)
        prepareBandsForCurrentRate();
}

void EQProcessor::process(juce::AudioBuffer<float>& buffer) noexcept
{
    if (globalParams.globalBypass)
        return;

    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    if (doubleBuffer.getNumSamples() < numSamples || doubleBuffer.getNumChannels() < numChannels)
        doubleBuffer.setSize(numChannels, numSamples, false, false, true);

    double inputRmsSum = 0.0;
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* src = buffer.getReadPointer(ch);
        double* dst = doubleBuffer.getWritePointer(ch);
        for (int i = 0; i < numSamples; ++i)
        {
            const double s = static_cast<double>(src[i]);
            dst[i] = s;
            inputRmsSum += s * s;
        }
    }

    // Check if any band is soloed
    int soloBandIdx = -1;
    for (int b = 0; b < kMaxBands; ++b)
    {
        const auto& p = cachedBandParams[static_cast<size_t>(b)];
        if (p.enabled && !p.bypassed && p.solo)
        {
            soloBandIdx = b;
            break;
        }
    }

    auto processEQAtBlock = [&](double* left, double* right, int nSamples) noexcept
    {
        if (soloBandIdx >= 0)
        {
            const auto& sp = cachedBandParams[static_cast<size_t>(soloBandIdx)];
            BandParameters audition = sp;
            audition.enabled = true;
            audition.bypassed = false;
            audition.solo = false;
            if (sp.type != FilterType::LowCut && sp.type != FilterType::HighCut)
            {
                audition.type = FilterType::BandPass;
                audition.q = std::clamp(sp.q, 0.5, 16.0);
            }
            soloAuditionBand.setParameters(audition);
            soloAuditionBand.processBlock(left, right, nSamples);
            return;
        }

        for (int b = 0; b < kMaxBands; ++b)
            bands[static_cast<size_t>(b)].processBlock(left, right, nSamples);
    };

    juce::dsp::AudioBlock<double> baseBlock(
        doubleBuffer.getArrayOfWritePointers(),
        static_cast<size_t>(numChannels),
        static_cast<size_t>(numSamples));

    juce::dsp::Oversampling<double>* activeOS = nullptr;
    if (globalParams.oversampling == OversamplingFactor::x2) activeOS = oversampler2x.get();
    else if (globalParams.oversampling == OversamplingFactor::x4) activeOS = oversampler4x.get();
    else if (globalParams.oversampling == OversamplingFactor::x8) activeOS = oversampler8x.get();

    if (activeOS != nullptr)
    {
        auto osBlock = activeOS->processSamplesUp(baseBlock);
        const int osSamples = static_cast<int>(osBlock.getNumSamples());
        double* leftPtr = osBlock.getChannelPointer(0);
        double* rightPtr = (osBlock.getNumChannels() > 1) ? osBlock.getChannelPointer(1) : nullptr;
        processEQAtBlock(leftPtr, rightPtr, osSamples);
        activeOS->processSamplesDown(baseBlock);
    }
    else
    {
        double* leftPtr = doubleBuffer.getWritePointer(0);
        double* rightPtr = (numChannels > 1) ? doubleBuffer.getWritePointer(1) : nullptr;
        processEQAtBlock(leftPtr, rightPtr, numSamples);
    }

    // Auto-gain estimation (smooth RMS matching when enabled)
    double autoGainMultiplier = 1.0;
    if (globalParams.autoGain && soloBandIdx < 0)
    {
        double outputRmsSum = 0.0;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const double* ptr = doubleBuffer.getReadPointer(ch);
            for (int i = 0; i < numSamples; ++i)
                outputRmsSum += ptr[i] * ptr[i];
        }
        const double inRms = std::sqrt(inputRmsSum / static_cast<double>(numChannels * numSamples) + 1e-12);
        const double outRms = std::sqrt(outputRmsSum / static_cast<double>(numChannels * numSamples) + 1e-12);
        const double targetRatio = (inRms > 1e-5 && outRms > 1e-5) ? std::clamp(inRms / outRms, 0.25, 4.0) : 1.0;
        autoGainEnvelope = 0.92 * autoGainEnvelope + 0.08 * targetRatio;
        autoGainMultiplier = autoGainEnvelope;
    }
    else
    {
        autoGainEnvelope = 1.0;
    }

    const double polarity = globalParams.phaseInvert ? -1.0 : 1.0;

    for (int i = 0; i < numSamples; ++i)
    {
        const double gain = smoothOutputGain.getNextValue() * autoGainMultiplier * polarity;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float outSample = static_cast<float>(doubleBuffer.getSample(ch, i) * gain);
            buffer.setSample(ch, i, outSample);
        }
    }
}

double EQProcessor::evaluateTotalMagnitudeDb(double freqHz) const noexcept
{
    const double effRate = getEffectiveSampleRate();
    double totalDb = 0.0;
    for (int b = 0; b < kMaxBands; ++b)
        totalDb += bands[static_cast<size_t>(b)].evaluateMagnitudeDb(freqHz, effRate);
    return totalDb;
}

double EQProcessor::evaluateBandMagnitudeDb(int bandIndex, double freqHz) const noexcept
{
    if (bandIndex < 0 || bandIndex >= kMaxBands)
        return 0.0;
    return bands[static_cast<size_t>(bandIndex)].evaluateMagnitudeDb(freqHz, getEffectiveSampleRate());
}

} // namespace openproeq::dsp
