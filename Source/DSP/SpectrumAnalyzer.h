#pragma once

#include <juce_dsp/juce_dsp.h>
#include <juce_core/juce_core.h>
#include <array>
#include <vector>

namespace openproeq::dsp
{

/**
 * Lock-free real-time FFT Spectrum Analyzer supporting Pre-EQ and Post-EQ streams,
 * 4096-point Hann windowing, 4.5 dB/oct pink-noise tilt, exponential smoothing,
 * peak hold, and freeze mode.
 */
class SpectrumAnalyzer
{
public:
    static constexpr int kFFTOrder = 12;
    static constexpr int kFFTSize = 1 << kFFTOrder;       // 4096
    static constexpr int kNumBins = kFFTSize / 2;         // 2048
    static constexpr int kRingBufferSize = kFFTSize * 4;

    SpectrumAnalyzer();

    void prepare(double sampleRate) noexcept;
    void reset() noexcept;

    /** Called on the audio thread (lock-free) */
    void pushAudioBlock(const juce::AudioBuffer<float>& buffer) noexcept;

    /** Called on the UI thread to process new FFT frames if available */
    bool processNextFFTFrame() noexcept;

    void setFrozen(bool shouldFreeze) noexcept { frozen = shouldFreeze; }
    bool isFrozen() const noexcept { return frozen; }

    void setTiltDbPerOct(float tiltDb) noexcept { tiltDbPerOct = tiltDb; }
    float getTiltDbPerOct() const noexcept { return tiltDbPerOct; }

    void setDecayRate(float smoothing) noexcept { decaySmoothing = std::clamp(smoothing, 0.5f, 0.98f); }

    float getMagnitudeDbAtFrequency(double freqHz) const noexcept;
    float getPeakHoldDbAtFrequency(double freqHz) const noexcept;
    double getSampleRate() const noexcept { return currentSampleRate; }

private:
    juce::dsp::FFT fft { kFFTOrder };
    juce::dsp::WindowingFunction<float> window { kFFTSize, juce::dsp::WindowingFunction<float>::hann };

    juce::AbstractFifo abstractFifo { kRingBufferSize };
    std::array<float, kRingBufferSize> ringBuffer {};

    std::array<float, kFFTSize> timeDomainBuffer {};
    std::array<float, kFFTSize * 2> fftData {};
    std::array<float, kNumBins> smoothedMagnitudesDb {};
    std::array<float, kNumBins> peakHoldDb {};

    double currentSampleRate = 44100.0;
    float tiltDbPerOct = 4.5f; // Pro-Q style pink-noise tilt
    float decaySmoothing = 0.82f;
    bool frozen = false;
};

} // namespace openproeq::dsp
