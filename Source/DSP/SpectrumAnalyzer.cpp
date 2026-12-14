#include "SpectrumAnalyzer.h"
#include <cmath>
#include <algorithm>

namespace openproeq::dsp
{

SpectrumAnalyzer::SpectrumAnalyzer()
{
    reset();
}

void SpectrumAnalyzer::prepare(double sampleRate) noexcept
{
    currentSampleRate = std::max(8000.0, sampleRate);
    reset();
}

void SpectrumAnalyzer::reset() noexcept
{
    abstractFifo.reset();
    ringBuffer.fill(0.0f);
    timeDomainBuffer.fill(0.0f);
    fftData.fill(0.0f);
    smoothedMagnitudesDb.fill(-120.0f);
    peakHoldDb.fill(-120.0f);
}

void SpectrumAnalyzer::pushAudioBlock(const juce::AudioBuffer<float>& buffer) noexcept
{
    if (frozen)
        return;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    const int freeSpace = abstractFifo.getFreeSpace();
    const int toWrite = std::min(numSamples, freeSpace);
    if (toWrite <= 0)
        return;

    const auto scope = abstractFifo.write(toWrite);
    const float invCh = 1.0f / static_cast<float>(numChannels);

    auto writeRange = [&](int startIdx, int count, int srcOffset) noexcept
    {
        for (int i = 0; i < count; ++i)
        {
            float sum = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                sum += buffer.getSample(ch, srcOffset + i);
            ringBuffer[static_cast<size_t>(startIdx + i)] = sum * invCh;
        }
    };

    if (scope.blockSize1 > 0)
        writeRange(scope.startIndex1, scope.blockSize1, 0);
    if (scope.blockSize2 > 0)
        writeRange(scope.startIndex2, scope.blockSize2, scope.blockSize1);
}

bool SpectrumAnalyzer::processNextFFTFrame() noexcept
{
    if (frozen)
        return false;

    const int ready = abstractFifo.getNumReady();
    if (ready < kFFTSize)
        return false;

    // If multiple frames are queued, skip older samples so we stay real-time
    if (ready > kFFTSize * 2)
    {
        const int toSkip = ready - kFFTSize;
        abstractFifo.finishedRead(toSkip);
    }

    const auto scope = abstractFifo.read(kFFTSize);
    if (scope.blockSize1 > 0)
        std::copy_n(ringBuffer.begin() + scope.startIndex1, scope.blockSize1, timeDomainBuffer.begin());
    if (scope.blockSize2 > 0)
        std::copy_n(ringBuffer.begin() + scope.startIndex2, scope.blockSize2, timeDomainBuffer.begin() + scope.blockSize1);

    std::copy(timeDomainBuffer.begin(), timeDomainBuffer.end(), fftData.begin());
    std::fill(fftData.begin() + kFFTSize, fftData.end(), 0.0f);

    window.multiplyWithWindowingTable(fftData.data(), kFFTSize);
    fft.performFrequencyOnlyForwardTransform(fftData.data());

    const float normFactor = 2.0f / static_cast<float>(kFFTSize);
    const float binHz = static_cast<float>(currentSampleRate) / static_cast<float>(kFFTSize);

    for (int bin = 1; bin < kNumBins; ++bin)
    {
        const float mag = fftData[static_cast<size_t>(bin)] * normFactor;
        float db = 20.0f * std::log10(std::max(1e-6f, mag));

        // Apply tilt centered at 1000 Hz (4.5 dB/oct makes pink noise flat)
        const float freq = static_cast<float>(bin) * binHz;
        const float octavesFrom1k = std::log2(std::max(10.0f, freq) / 1000.0f);
        db += tiltDbPerOct * octavesFrom1k;
        db = std::clamp(db, -120.0f, 12.0f);

        const float prev = smoothedMagnitudesDb[static_cast<size_t>(bin)];
        // Fast attack, smooth decay
        const float coeff = (db > prev) ? 0.35f : decaySmoothing;
        const float smoothed = coeff * prev + (1.0f - coeff) * db;
        smoothedMagnitudesDb[static_cast<size_t>(bin)] = smoothed;

        float& peak = peakHoldDb[static_cast<size_t>(bin)];
        if (smoothed >= peak)
            peak = smoothed;
        else
            peak = std::max(smoothed, peak - 0.15f);
    }

    smoothedMagnitudesDb[0] = smoothedMagnitudesDb[1];
    peakHoldDb[0] = peakHoldDb[1];
    return true;
}

float SpectrumAnalyzer::getMagnitudeDbAtFrequency(double freqHz) const noexcept
{
    const double binPos = freqHz * static_cast<double>(kFFTSize) / std::max(1.0, currentSampleRate);
    const int bin0 = std::clamp(static_cast<int>(std::floor(binPos)), 0, kNumBins - 2);
    const float frac = static_cast<float>(binPos - static_cast<double>(bin0));
    return smoothedMagnitudesDb[static_cast<size_t>(bin0)] * (1.0f - frac)
         + smoothedMagnitudesDb[static_cast<size_t>(bin0 + 1)] * frac;
}

float SpectrumAnalyzer::getPeakHoldDbAtFrequency(double freqHz) const noexcept
{
    const double binPos = freqHz * static_cast<double>(kFFTSize) / std::max(1.0, currentSampleRate);
    const int bin0 = std::clamp(static_cast<int>(std::floor(binPos)), 0, kNumBins - 2);
    const float frac = static_cast<float>(binPos - static_cast<double>(bin0));
    return peakHoldDb[static_cast<size_t>(bin0)] * (1.0f - frac)
         + peakHoldDb[static_cast<size_t>(bin0 + 1)] * frac;
}

} // namespace openproeq::dsp
