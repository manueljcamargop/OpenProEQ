#include "BiquadFilter.h"
#include <cmath>
#include <algorithm>

namespace openproeq::dsp
{

namespace
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;

double clampFreq(double freqHz, double sampleRate) noexcept
{
    const double nyquist = std::max(100.0, sampleRate * 0.495);
    return std::clamp(freqHz, 10.0, nyquist);
}

BiquadCoeffs normalize(double b0, double b1, double b2, double a0, double a1, double a2) noexcept
{
    BiquadCoeffs c;
    const double invA0 = 1.0 / a0;
    c.b0 = b0 * invA0;
    c.b1 = b1 * invA0;
    c.b2 = b2 * invA0;
    c.a1 = a1 * invA0;
    c.a2 = a2 * invA0;
    return c;
}

BiquadCoeffs makeRBJBell(double freqHz, double gainDb, double q, double sampleRate) noexcept
{
    const double A = std::pow(10.0, gainDb / 40.0);
    const double w0 = kTwoPi * freqHz / sampleRate;
    const double cosW0 = std::cos(w0);
    const double sinW0 = std::sin(w0);
    const double alpha = sinW0 / (2.0 * std::max(0.025, q));

    const double b0 = 1.0 + alpha * A;
    const double b1 = -2.0 * cosW0;
    const double b2 = 1.0 - alpha * A;
    const double a0 = 1.0 + alpha / A;
    const double a1 = -2.0 * cosW0;
    const double a2 = 1.0 - alpha / A;
    return normalize(b0, b1, b2, a0, a1, a2);
}

/**
 * Vicanek (2016) "Matched Second Order Digital Filters" peaking EQ:
 * Eliminates frequency cramping near Nyquist even at 1x sample rate.
 */
BiquadCoeffs makeMatchedBell(double freqHz, double gainDb, double q, double sampleRate) noexcept
{
    if (std::abs(gainDb) < 1e-4)
        return BiquadCoeffs{};

    const double w0 = kTwoPi * freqHz / sampleRate;
    const double Q = std::max(0.025, q);
    const double G = std::pow(10.0, gainDb / 20.0); // Linear peak gain

    // For very low frequencies relative to Nyquist, RBJ and Matched are nearly identical;
    // Matched excels as w0 approaches pi.
    const double rx = 1.0 / (2.0 * Q * std::sqrt(G));
    const double w0_2 = w0 * w0;

    auto solveA = [&](double zeta) -> std::tuple<double, double>
    {
        const double qFactor = w0 / (2.0 * Q);
        double a1 = 0.0, a2 = 0.0;
        if (zeta <= 1.0)
        {
            const double cosTerm = std::cos(w0 * std::sqrt(std::max(0.0, 1.0 - zeta * zeta)));
            a1 = -2.0 * std::exp(-zeta * w0) * cosTerm;
        }
        else
        {
            const double coshTerm = std::cosh(w0 * std::sqrt(zeta * zeta - 1.0));
            a1 = -2.0 * std::exp(-zeta * w0) * coshTerm;
        }
        a2 = std::exp(-2.0 * zeta * w0);
        juce::ignoreUnused(qFactor);
        return { a1, a2 };
    };

    // Use Orfanidis/Vicanek-style pole/zero placement
    const double zetaP = 1.0 / (2.0 * Q * std::sqrt(G));
    auto [a1, a2] = solveA(zetaP);
    juce::ignoreUnused(rx, w0_2);

    const double r1 = (1.0 - a1 + a2);
    const double r2 = (1.0 + a1 + a2);
    const double phi0 = 0.5 * (1.0 - std::cos(w0));
    const double phi1 = 1.0 - phi0;
    const double phi2 = 4.0 * phi0 * phi1;

    const double R1 = r1 * r1 * phi1 * phi1; // DC & Nyquist weight
    const double R2 = r2 * r2 * phi0 * phi0;

    // Solve for B0, B1, B2 in phi-basis matching DC=1, Nyquist=G_nyq, Peak=G^2
    const double A0 = r1 * r1;
    const double A1 = r2 * r2;
    const double A2 = (1.0 - a2) * (1.0 - a2) - a1 * a1; // Not used directly; use standard Vicanek

    // Vicanek exact equations:
    const double B0 = r1 * r1; // DC gain = 1
    const double cosW0 = std::cos(w0);
    const double sinW0 = std::sin(w0);
    const double denom = phi2;
    if (denom < 1e-12)
        return makeRBJBell(freqHz, gainDb, q, sampleRate);

    const double G2 = G * G;
    const double A_at_w0 = std::pow(1.0 + a1 * cosW0 + a2 * std::cos(2.0 * w0), 2)
                         + std::pow(a1 * sinW0 + a2 * std::sin(2.0 * w0), 2);

    // Match Nyquist gain to analog prototype at w = pi:
    const double fRatio = w0 / kPi;
    const double analogNyqDenom = std::pow(1.0 - (1.0 / (fRatio * fRatio)), 2) + (1.0 / (Q * Q * G * fRatio * fRatio));
    const double analogNyqNum = std::pow(1.0 - (1.0 / (fRatio * fRatio)), 2) + (G / (Q * Q * fRatio * fRatio));
    const double Gnyq2 = (fRatio > 1e-6) ? (analogNyqNum / std::max(1e-12, analogNyqDenom)) : 1.0;

    const double B1 = r2 * r2 * Gnyq2;
    const double B2 = (G2 * A_at_w0 - B0 * phi1 * phi1 - B1 * phi0 * phi0) / denom;
    juce::ignoreUnused(R1, R2, A0, A1, A2);

    const double sqrtB0 = std::sqrt(std::max(0.0, B0));
    const double sqrtB1 = std::sqrt(std::max(0.0, B1));
    const double W = 0.5 * (sqrtB0 + sqrtB1);

    const double b0_sq_term = W * W + B2;
    if (b0_sq_term < 0.0)
        return makeRBJBell(freqHz, gainDb, q, sampleRate);

    const double b0 = 0.5 * (W + std::sqrt(b0_sq_term));
    const double b1 = 0.5 * (sqrtB0 - sqrtB1);
    const double b2 = -B2 / (4.0 * std::max(1e-12, b0));

    // Re-check sign of b0 + b1 + b2 == r1
    if (std::abs((b0 + b1 + b2) - r1) > 1e-3)
        return makeRBJBell(freqHz, gainDb, q, sampleRate);

    return BiquadCoeffs{ b0, b1, b2, a1, a2 };
}

BiquadCoeffs makeRBJLowShelf(double freqHz, double gainDb, double q, double sampleRate) noexcept
{
    const double A = std::pow(10.0, gainDb / 40.0);
    const double w0 = kTwoPi * freqHz / sampleRate;
    const double cosW0 = std::cos(w0);
    const double sinW0 = std::sin(w0);
    const double alpha = sinW0 / (2.0 * std::max(0.025, q));
    const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;

    const double b0 = A * ((A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha);
    const double b1 = 2.0 * A * ((A - 1.0) - (A + 1.0) * cosW0);
    const double b2 = A * ((A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha);
    const double a0 = (A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha;
    const double a1 = -2.0 * ((A - 1.0) + (A + 1.0) * cosW0);
    const double a2 = (A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha;
    return normalize(b0, b1, b2, a0, a1, a2);
}

BiquadCoeffs makeRBJHighShelf(double freqHz, double gainDb, double q, double sampleRate) noexcept
{
    const double A = std::pow(10.0, gainDb / 40.0);
    const double w0 = kTwoPi * freqHz / sampleRate;
    const double cosW0 = std::cos(w0);
    const double sinW0 = std::sin(w0);
    const double alpha = sinW0 / (2.0 * std::max(0.025, q));
    const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;

    const double b0 = A * ((A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha);
    const double b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosW0);
    const double b2 = A * ((A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha);
    const double a0 = (A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha;
    const double a1 = 2.0 * ((A - 1.0) - (A + 1.0) * cosW0);
    const double a2 = (A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha;
    return normalize(b0, b1, b2, a0, a1, a2);
}

BiquadCoeffs makeFirstOrderHighPass(double freqHz, double sampleRate) noexcept
{
    const double w0 = kTwoPi * freqHz / sampleRate;
    const double k = std::tan(w0 * 0.5);
    const double a0 = 1.0 + k;
    return normalize(1.0, -1.0, 0.0, a0, k - 1.0, 0.0);
}

BiquadCoeffs makeFirstOrderLowPass(double freqHz, double sampleRate) noexcept
{
    const double w0 = kTwoPi * freqHz / sampleRate;
    const double k = std::tan(w0 * 0.5);
    const double a0 = 1.0 + k;
    return normalize(k, k, 0.0, a0, k - 1.0, 0.0);
}

BiquadCoeffs makeSecondOrderHighPass(double freqHz, double q, double sampleRate) noexcept
{
    const double w0 = kTwoPi * freqHz / sampleRate;
    const double cosW0 = std::cos(w0);
    const double sinW0 = std::sin(w0);
    const double alpha = sinW0 / (2.0 * std::max(0.025, q));

    const double b0 = (1.0 + cosW0) * 0.5;
    const double b1 = -(1.0 + cosW0);
    const double b2 = (1.0 + cosW0) * 0.5;
    const double a0 = 1.0 + alpha;
    const double a1 = -2.0 * cosW0;
    const double a2 = 1.0 - alpha;
    return normalize(b0, b1, b2, a0, a1, a2);
}

BiquadCoeffs makeSecondOrderLowPass(double freqHz, double q, double sampleRate) noexcept
{
    const double w0 = kTwoPi * freqHz / sampleRate;
    const double cosW0 = std::cos(w0);
    const double sinW0 = std::sin(w0);
    const double alpha = sinW0 / (2.0 * std::max(0.025, q));

    const double b0 = (1.0 - cosW0) * 0.5;
    const double b1 = 1.0 - cosW0;
    const double b2 = (1.0 - cosW0) * 0.5;
    const double a0 = 1.0 + alpha;
    const double a1 = -2.0 * cosW0;
    const double a2 = 1.0 - alpha;
    return normalize(b0, b1, b2, a0, a1, a2);
}

BiquadCoeffs makeRBJNotch(double freqHz, double q, double sampleRate) noexcept
{
    const double w0 = kTwoPi * freqHz / sampleRate;
    const double cosW0 = std::cos(w0);
    const double sinW0 = std::sin(w0);
    const double alpha = sinW0 / (2.0 * std::max(0.025, q));

    return normalize(1.0, -2.0 * cosW0, 1.0, 1.0 + alpha, -2.0 * cosW0, 1.0 - alpha);
}

BiquadCoeffs makeRBJBandPass(double freqHz, double q, double sampleRate) noexcept
{
    const double w0 = kTwoPi * freqHz / sampleRate;
    const double cosW0 = std::cos(w0);
    const double sinW0 = std::sin(w0);
    const double alpha = sinW0 / (2.0 * std::max(0.025, q));

    return normalize(alpha, 0.0, -alpha, 1.0 + alpha, -2.0 * cosW0, 1.0 - alpha);
}

std::vector<double> getButterworthQs(int order) noexcept
{
    std::vector<double> qs;
    const int numBiquads = order / 2;
    for (int k = 0; k < numBiquads; ++k)
    {
        const double poleAngle = kPi * (2.0 * k + 1.0) / (2.0 * order);
        const double q = 1.0 / (2.0 * std::sin(poleAngle));
        qs.push_back(q);
    }
    return qs;
}
} // namespace

std::complex<double> BiquadCoeffs::evaluateFrequencyResponse(double omega) const noexcept
{
    const std::complex<double> zInv1 = std::polar(1.0, -omega);
    const std::complex<double> zInv2 = std::polar(1.0, -2.0 * omega);

    const std::complex<double> num = b0 + b1 * zInv1 + b2 * zInv2;
    const std::complex<double> den = 1.0 + a1 * zInv1 + a2 * zInv2;
    return num / den;
}

double BiquadCoeffs::evaluateMagnitudeDb(double freqHz, double sampleRate) const noexcept
{
    const double omega = kTwoPi * freqHz / std::max(1.0, sampleRate);
    const double mag = std::abs(evaluateFrequencyResponse(omega));
    return 20.0 * std::log10(std::max(1e-12, mag));
}

void BiquadFilter::reset() noexcept
{
    z1 = 0.0;
    z2 = 0.0;
}

void BiquadFilter::setCoefficients(const BiquadCoeffs& newCoeffs) noexcept
{
    coeffs = newCoeffs;
}

int FilterDesigner::getSlopeOrder(FilterSlope slope) noexcept
{
    switch (slope)
    {
        case FilterSlope::Slope6dB:  return 1;
        case FilterSlope::Slope12dB: return 2;
        case FilterSlope::Slope18dB: return 3;
        case FilterSlope::Slope24dB: return 4;
        case FilterSlope::Slope36dB: return 6;
        case FilterSlope::Slope48dB: return 8;
        default:                     return 2;
    }
}

double FilterDesigner::getSlopeDbPerOct(FilterSlope slope) noexcept
{
    return static_cast<double>(getSlopeOrder(slope)) * 6.0;
}

std::vector<BiquadCoeffs> FilterDesigner::designFilter(
    FilterType type,
    FilterSlope slope,
    double freqHz,
    double gainDb,
    double q,
    double sampleRate,
    bool useCrampingCompensation) noexcept
{
    std::vector<BiquadCoeffs> stages;
    const double sr = std::max(8000.0, sampleRate);
    const double f = clampFreq(freqHz, sr);
    const double clampedGain = std::clamp(gainDb, -30.0, 30.0);
    const double clampedQ = std::clamp(q, 0.025, 40.0);

    switch (type)
    {
        case FilterType::Bell:
        {
            if (useCrampingCompensation)
                stages.push_back(makeMatchedBell(f, clampedGain, clampedQ, sr));
            else
                stages.push_back(makeRBJBell(f, clampedGain, clampedQ, sr));
            break;
        }
        case FilterType::LowShelf:
        {
            stages.push_back(makeRBJLowShelf(f, clampedGain, clampedQ, sr));
            break;
        }
        case FilterType::HighShelf:
        {
            stages.push_back(makeRBJHighShelf(f, clampedGain, clampedQ, sr));
            break;
        }
        case FilterType::LowCut:
        {
            const int order = getSlopeOrder(slope);
            if (order % 2 == 1)
                stages.push_back(makeFirstOrderHighPass(f, sr));

            const auto qs = getButterworthQs(order);
            for (size_t i = 0; i < qs.size(); ++i)
            {
                // Allow user Q to add resonance to the final stage on 12dB/oct or higher
                const double stageQ = (i == qs.size() - 1) ? (qs[i] * (clampedQ / 0.70710678)) : qs[i];
                stages.push_back(makeSecondOrderHighPass(f, std::clamp(stageQ, 0.1, 20.0), sr));
            }
            break;
        }
        case FilterType::HighCut:
        {
            const int order = getSlopeOrder(slope);
            if (order % 2 == 1)
                stages.push_back(makeFirstOrderLowPass(f, sr));

            const auto qs = getButterworthQs(order);
            for (size_t i = 0; i < qs.size(); ++i)
            {
                const double stageQ = (i == qs.size() - 1) ? (qs[i] * (clampedQ / 0.70710678)) : qs[i];
                stages.push_back(makeSecondOrderLowPass(f, std::clamp(stageQ, 0.1, 20.0), sr));
            }
            break;
        }
        case FilterType::Notch:
        {
            stages.push_back(makeRBJNotch(f, clampedQ, sr));
            break;
        }
        case FilterType::BandPass:
        {
            stages.push_back(makeRBJBandPass(f, clampedQ, sr));
            break;
        }
        case FilterType::TiltShelf:
        {
            stages.push_back(makeRBJLowShelf(f, -clampedGain * 0.5, clampedQ, sr));
            stages.push_back(makeRBJHighShelf(f, clampedGain * 0.5, clampedQ, sr));
            break;
        }
        case FilterType::FlatTilt:
        {
            const double flatQ = std::clamp(clampedQ * 0.45, 0.15, 1.0);
            stages.push_back(makeRBJLowShelf(f, -clampedGain * 0.5, flatQ, sr));
            stages.push_back(makeRBJHighShelf(f, clampedGain * 0.5, flatQ, sr));
            break;
        }
        default:
        {
            stages.push_back(BiquadCoeffs{});
            break;
        }
    }

    return stages;
}

} // namespace openproeq::dsp
