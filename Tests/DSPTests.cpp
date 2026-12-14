#include "../Source/DSP/BiquadFilter.h"
#include "../Source/DSP/EQBand.h"
#include "../Source/DSP/EQProcessor.h"
#include "../Source/DSP/SpectrumAnalyzer.h"
#include "../Source/Pedagogy/PedagogicalDatabase.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

#define TEST_ASSERT(cond) \
    do { if (!(cond)) { std::cerr << "Assertion failed: " #cond " at line " << __LINE__ << "\n"; std::exit(1); } } while (false)

using namespace openproeq::dsp;
using namespace openproeq::pedagogy;

namespace
{
constexpr double kPi = 3.14159265358979323846;

bool approxEqual(double a, double b, double tol = 0.25)
{
    return std::abs(a - b) <= tol;
}

void testBellAndCrampingCompensation()
{
    const double sr = 44100.0;
    const auto coeffs = FilterDesigner::designFilter(FilterType::Bell, FilterSlope::Slope12dB, 16000.0, 6.0, 1.5, sr, true);
    TEST_ASSERT(coeffs.size() == 1);
    const double magAtCenter = coeffs[0].evaluateMagnitudeDb(16000.0, sr);
    const double magAtDc = coeffs[0].evaluateMagnitudeDb(20.0, sr);
    TEST_ASSERT(approxEqual(magAtCenter, 6.0, 0.35));
    TEST_ASSERT(approxEqual(magAtDc, 0.0, 0.1));
    std::cout << "[PASS] testBellAndCrampingCompensation (16 kHz @ 44.1 kHz mag = " << magAtCenter << " dB)\n";
}

void testAllFilterTypesAndSlopes()
{
    const double sr = 48000.0;
    for (int t = 0; t < static_cast<int>(FilterType::NumTypes); ++t)
    {
        const auto type = static_cast<FilterType>(t);
        const auto stages = FilterDesigner::designFilter(type, FilterSlope::Slope24dB, 1000.0, 6.0, 1.0, sr, true);
        TEST_ASSERT(!stages.empty());
    }

    // LowCut 24 dB/oct should attenuate well below cutoff and pass above
    EQBand lpf;
    lpf.prepare(sr);
    BandParameters bp;
    bp.enabled = true;
    bp.type = FilterType::LowCut;
    bp.slope = FilterSlope::Slope24dB;
    bp.freqHz = 200.0;
    lpf.setParameters(bp);

    const double mag50 = lpf.evaluateMagnitudeDb(50.0, sr);
    const double mag2000 = lpf.evaluateMagnitudeDb(2000.0, sr);
    TEST_ASSERT(mag50 < -40.0);
    TEST_ASSERT(approxEqual(mag2000, 0.0, 0.1));
    std::cout << "[PASS] testAllFilterTypesAndSlopes (LowCut 24dB/oct @ 50Hz = " << mag50 << " dB)\n";
}

void testOversamplingAntiAliasing()
{
    EQProcessor eq;
    eq.prepare(44100.0, 512, 2);

    BandParameters bp;
    bp.enabled = true;
    bp.type = FilterType::Bell;
    bp.freqHz = 12000.0;
    bp.gainDb = 6.0;
    bp.q = 1.2;
    eq.setBandParameters(0, bp);

    for (auto factor : { OversamplingFactor::x1, OversamplingFactor::x2, OversamplingFactor::x4, OversamplingFactor::x8 })
    {
        GlobalEQParameters gp;
        gp.oversampling = factor;
        eq.setGlobalParameters(gp);

        juce::AudioBuffer<float> buf(2, 512);
        for (int i = 0; i < 512; ++i)
        {
            const float s = 0.5f * std::sin(2.0f * static_cast<float>(kPi) * 12000.0f * static_cast<float>(i) / 44100.0f);
            buf.setSample(0, i, s);
            buf.setSample(1, i, s);
        }

        eq.process(buf);

        for (int ch = 0; ch < 2; ++ch)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float v = buf.getSample(ch, i);
                TEST_ASSERT(std::isfinite(v));
                TEST_ASSERT(std::abs(v) < 4.0f);
            }
        }
    }
    std::cout << "[PASS] testOversamplingAntiAliasing (1x, 2x, 4x, 8x)\n";
}

void testMidSideRouting()
{
    EQBand band;
    band.prepare(48000.0);
    BandParameters bp;
    bp.enabled = true;
    bp.type = FilterType::Bell;
    bp.stereo = StereoPlacement::Side;
    bp.freqHz = 1000.0;
    bp.gainDb = 12.0;
    bp.q = 1.0;
    band.setParameters(bp);

    // Pure mono signal (L == R) has zero Side energy, so Side EQ must leave it unchanged
    double l = 0.5, r = 0.5;
    band.processSample(l, r);
    TEST_ASSERT(approxEqual(l, 0.5, 1e-6));
    TEST_ASSERT(approxEqual(r, 0.5, 1e-6));
    std::cout << "[PASS] testMidSideRouting\n";
}

void testSpectrumAnalyzer()
{
    SpectrumAnalyzer analyzer;
    analyzer.prepare(48000.0);

    juce::AudioBuffer<float> buf(2, SpectrumAnalyzer::kFFTSize);
    for (int i = 0; i < SpectrumAnalyzer::kFFTSize; ++i)
    {
        const float s = 0.8f * std::sin(2.0f * static_cast<float>(kPi) * 1000.0f * static_cast<float>(i) / 48000.0f);
        buf.setSample(0, i, s);
        buf.setSample(1, i, s);
    }

    analyzer.pushAudioBlock(buf);
    const bool processed = analyzer.processNextFFTFrame();
    TEST_ASSERT(processed);

    const float mag1k = analyzer.getMagnitudeDbAtFrequency(1000.0);
    const float mag200 = analyzer.getMagnitudeDbAtFrequency(200.0);
    TEST_ASSERT(mag1k > mag200 + 20.0f);
    std::cout << "[PASS] testSpectrumAnalyzer (1kHz=" << mag1k << " dB, 200Hz=" << mag200 << " dB)\n";
}

void testPedagogicalDatabase()
{
    TEST_ASSERT(PedagogicalDatabase::getFrequencyZones().size() == 7);
    TEST_ASSERT(!PedagogicalDatabase::getInstrumentGuides().empty());
    TEST_ASSERT(PedagogicalDatabase::frequencyToNoteName(440.0) == "A4");
    TEST_ASSERT(PedagogicalDatabase::findZoneForFrequency(350.0)->minHz == 250.0);
    TEST_ASSERT(!PedagogicalDatabase::getOversamplingExplanation(OversamplingFactor::x4, Language::ES).empty());
    TEST_ASSERT(!PedagogicalDatabase::getOversamplingExplanation(OversamplingFactor::x4, Language::EN).empty());
    std::cout << "[PASS] testPedagogicalDatabase\n";
}
} // namespace

int main()
{
    testBellAndCrampingCompensation();
    testAllFilterTypesAndSlopes();
    testOversamplingAntiAliasing();
    testMidSideRouting();
    testSpectrumAnalyzer();
    testPedagogicalDatabase();
    std::cout << "All OpenProEQ DSP & Pedagogy tests passed!\n";
    return 0;
}
