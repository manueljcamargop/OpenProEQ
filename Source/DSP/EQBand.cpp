#include "EQBand.h"
#include <cmath>
#include <complex>

namespace openproeq::dsp
{

namespace
{
constexpr double kTwoPi = 2.0 * 3.14159265358979323846;
constexpr double kInvSqrt2 = 0.70710678118654752440;
}

void EQBand::prepare(double sampleRate) noexcept
{
    currentSampleRate = std::max(8000.0, sampleRate);
    const double rampSeconds = 0.015; // 15 ms smooth parameter ramp

    smoothFreq.reset(currentSampleRate, rampSeconds);
    smoothGain.reset(currentSampleRate, rampSeconds);
    smoothQ.reset(currentSampleRate, rampSeconds);

    smoothFreq.setCurrentAndTargetValue(targetParams.freqHz);
    smoothGain.setCurrentAndTargetValue(targetParams.gainDb);
    smoothQ.setCurrentAndTargetValue(targetParams.q);

    reset();
    updateCoefficients(targetParams.freqHz, targetParams.gainDb, targetParams.q);
}

void EQBand::reset() noexcept
{
    for (auto& s : stagesL) s.reset();
    for (auto& s : stagesR) s.reset();
}

void EQBand::setParameters(const BandParameters& params) noexcept
{
    const bool topologyChanged = (params.type != targetParams.type)
                              || (params.slope != targetParams.slope)
                              || (params.enabled != targetParams.enabled)
                              || (params.bypassed != targetParams.bypassed);

    targetParams = params;
    smoothFreq.setTargetValue(std::clamp(params.freqHz, 10.0, currentSampleRate * 0.49));
    smoothGain.setTargetValue(std::clamp(params.gainDb, -30.0, 30.0));
    smoothQ.setTargetValue(std::clamp(params.q, 0.025, 40.0));

    if (topologyChanged || !smoothFreq.isSmoothing())
    {
        updateCoefficients(smoothFreq.getCurrentValue(),
                           smoothGain.getCurrentValue(),
                           smoothQ.getCurrentValue());
    }
}

void EQBand::updateCoefficients(double freqHz, double gainDb, double q) noexcept
{
    const auto coeffsList = FilterDesigner::designFilter(
        targetParams.type,
        targetParams.slope,
        freqHz,
        gainDb,
        q,
        currentSampleRate,
        true /* cramping compensation */);

    numActiveStages = std::min(kMaxStages, static_cast<int>(coeffsList.size()));
    for (int i = 0; i < numActiveStages; ++i)
    {
        stagesL[static_cast<size_t>(i)].setCoefficients(coeffsList[static_cast<size_t>(i)]);
        stagesR[static_cast<size_t>(i)].setCoefficients(coeffsList[static_cast<size_t>(i)]);
    }
}

void EQBand::processSample(double& left, double& right) noexcept
{
    if (!isActive())
        return;

    if (smoothFreq.isSmoothing() || smoothGain.isSmoothing() || smoothQ.isSmoothing())
    {
        updateCoefficients(smoothFreq.getNextValue(),
                           smoothGain.getNextValue(),
                           smoothQ.getNextValue());
    }

    auto filterL = [&](double x) noexcept -> double
    {
        for (int i = 0; i < numActiveStages; ++i)
            x = stagesL[static_cast<size_t>(i)].processSample(x);
        return x;
    };

    auto filterR = [&](double x) noexcept -> double
    {
        for (int i = 0; i < numActiveStages; ++i)
            x = stagesR[static_cast<size_t>(i)].processSample(x);
        return x;
    };

    switch (targetParams.stereo)
    {
        case StereoPlacement::Stereo:
        {
            left = filterL(left);
            right = filterR(right);
            break;
        }
        case StereoPlacement::Left:
        {
            left = filterL(left);
            break;
        }
        case StereoPlacement::Right:
        {
            right = filterR(right);
            break;
        }
        case StereoPlacement::Mid:
        {
            const double mid = (left + right) * kInvSqrt2;
            const double side = (left - right) * kInvSqrt2;
            const double filteredMid = filterL(mid);
            left = (filteredMid + side) * kInvSqrt2;
            right = (filteredMid - side) * kInvSqrt2;
            break;
        }
        case StereoPlacement::Side:
        {
            const double mid = (left + right) * kInvSqrt2;
            const double side = (left - right) * kInvSqrt2;
            const double filteredSide = filterR(side);
            left = (mid + filteredSide) * kInvSqrt2;
            right = (mid - filteredSide) * kInvSqrt2;
            break;
        }
        default:
            break;
    }
}

void EQBand::processBlock(double* leftChannel, double* rightChannel, int numSamples) noexcept
{
    if (!isActive())
        return;

    for (int i = 0; i < numSamples; ++i)
    {
        double l = leftChannel[i];
        double r = (rightChannel != nullptr) ? rightChannel[i] : l;
        processSample(l, r);
        leftChannel[i] = l;
        if (rightChannel != nullptr)
            rightChannel[i] = r;
    }
}

double EQBand::evaluateMagnitudeDb(double freqHz, double displaySampleRate) const noexcept
{
    if (!isActive())
        return 0.0;

    const auto coeffsList = FilterDesigner::designFilter(
        targetParams.type,
        targetParams.slope,
        targetParams.freqHz,
        targetParams.gainDb,
        targetParams.q,
        displaySampleRate,
        true);

    const double omega = kTwoPi * freqHz / std::max(1.0, displaySampleRate);
    std::complex<double> totalResponse(1.0, 0.0);
    for (const auto& c : coeffsList)
        totalResponse *= c.evaluateFrequencyResponse(omega);

    const double mag = std::abs(totalResponse);
    return 20.0 * std::log10(std::max(1e-12, mag));
}

} // namespace openproeq::dsp
