#pragma once

#include "../DSP/BiquadFilter.h"
#include <juce_graphics/juce_graphics.h>
#include <string>
#include <vector>

namespace openproeq::pedagogy
{

enum class Language
{
    ES = 0,
    EN
};

struct FrequencyZone
{
    double minHz;
    double maxHz;
    juce::Colour colour;
    std::string nameES;
    std::string nameEN;
    std::string descriptionES;
    std::string descriptionEN;
    std::string tipES;
    std::string tipEN;
};

struct InstrumentMarker
{
    double freqHz;
    double suggestedGainDb;
    double suggestedQ;
    openproeq::dsp::FilterType suggestedType;
    std::string labelES;
    std::string labelEN;
    std::string reasonES;
    std::string reasonEN;
};

struct InstrumentGuide
{
    std::string id;
    std::string nameES;
    std::string nameEN;
    std::vector<InstrumentMarker> markers;
};

class PedagogicalDatabase
{
public:
    static const std::vector<FrequencyZone>& getFrequencyZones();
    static const std::vector<InstrumentGuide>& getInstrumentGuides();

    static const FrequencyZone* findZoneForFrequency(double freqHz);

    static std::string getFilterTypeExplanation(openproeq::dsp::FilterType type, Language lang);
    static std::string getQExplanation(double q, Language lang);
    static std::string getSlopeExplanation(openproeq::dsp::FilterSlope slope, Language lang);
    static std::string getOversamplingExplanation(openproeq::dsp::OversamplingFactor factor, Language lang);
    static std::string getStereoExplanation(openproeq::dsp::StereoPlacement stereo, Language lang);

    static std::string frequencyToNoteName(double freqHz);
};

} // namespace openproeq::pedagogy
