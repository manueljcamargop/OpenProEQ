#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <complex>
#include <vector>

namespace openproeq::dsp
{

enum class FilterType : int
{
    Bell = 0,
    LowShelf,
    HighShelf,
    LowCut,
    HighCut,
    Notch,
    BandPass,
    TiltShelf,
    FlatTilt,
    NumTypes
};

enum class FilterSlope : int
{
    Slope6dB = 0,
    Slope12dB,
    Slope18dB,
    Slope24dB,
    Slope36dB,
    Slope48dB,
    NumSlopes
};

enum class StereoPlacement : int
{
    Stereo = 0,
    Left,
    Right,
    Mid,
    Side,
    NumPlacements
};

enum class OversamplingFactor : int
{
    x1 = 0, // Off (uses matched-Z / cramping compensation)
    x2,     // 2x Oversampling (Anti-Aliasing + Cramping-Free)
    x4,     // 4x Oversampling
    x8      // 8x Oversampling
};

struct BiquadCoeffs
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a1 = 0.0, a2 = 0.0; // Normalized so a0 = 1.0

    std::complex<double> evaluateFrequencyResponse(double omega) const noexcept;
    double evaluateMagnitudeDb(double freqHz, double sampleRate) const noexcept;
};

/**
 * Direct Form II Transposed 64-bit double-precision Biquad filter.
 * Double precision prevents quantization noise and limit cycles at low frequencies
 * (e.g., 20-40 Hz) even at high oversampling rates (e.g., 384 kHz).
 */
class BiquadFilter
{
public:
    BiquadFilter() = default;

    void reset() noexcept;
    void setCoefficients(const BiquadCoeffs& newCoeffs) noexcept;
    const BiquadCoeffs& getCoefficients() const noexcept { return coeffs; }

    inline double processSample(double x) noexcept
    {
        const double y = coeffs.b0 * x + z1;
        z1 = coeffs.b1 * x - coeffs.a1 * y + z2;
        z2 = coeffs.b2 * x - coeffs.a2 * y;
        return y;
    }

private:
    BiquadCoeffs coeffs;
    double z1 = 0.0;
    double z2 = 0.0;
};

/**
 * Computes RBJ Audio EQ Cookbook + Orfanidis / Matched-Z cramping-free coefficients
 * and cascaded Butterworth stages for variable slopes (6 to 48 dB/oct).
 */
class FilterDesigner
{
public:
    static std::vector<BiquadCoeffs> designFilter(
        FilterType type,
        FilterSlope slope,
        double freqHz,
        double gainDb,
        double q,
        double sampleRate,
        bool useCrampingCompensation = true) noexcept;

    static int getSlopeOrder(FilterSlope slope) noexcept;
    static double getSlopeDbPerOct(FilterSlope slope) noexcept;
};

} // namespace openproeq::dsp
