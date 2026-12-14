#include "PedagogicalDatabase.h"
#include <cmath>
#include <array>
#include <sstream>
#include <iomanip>

namespace openproeq::pedagogy
{

using namespace openproeq::dsp;

const std::vector<FrequencyZone>& PedagogicalDatabase::getFrequencyZones()
{
    static const std::vector<FrequencyZone> zones = {
        {
            20.0, 60.0, juce::Colour(0xFF7B61FF),
            "Sub-Graves", "Sub-Bass",
            "Energía física y peso profundo (bombo sub, sintetizadores, bajo eléctrico). Poco contenido melódico.",
            "Physical weight and deep rumble (sub kick, synth bass, lowest bass notes). Felt more than heard.",
            "Usa Low Cut (HPF) en voces, guitarras y platos para limpiar barro y ganar headroom.",
            "Use a Low Cut (HPF) on vocals, guitars, and overheads to remove rumble and free headroom."
        },
        {
            60.0, 250.0, juce::Colour(0xFF3B82F6),
            "Graves / Cuerpo", "Bass / Warmth",
            "Calidez, cuerpo y fundamental de bajo, bombo, caja y voz masculina.",
            "Warmth, fullness, and fundamentals of bass, kick, snare, and lower vocals.",
            "Cortar ligeramente entre 150-250 Hz evita sonido encajonado; realzar da cuerpo.",
            "Gentle cuts around 150-250 Hz reduce boxiness; boosts add warmth and weight."
        },
        {
            250.0, 500.0, juce::Colour(0xFF10B981),
            "Medios-Graves (Barro)", "Low-Mids (Mud)",
            "Zona crítica de 'barro' o congestión si se acumulan muchos instrumentos.",
            "Critical 'mud' and congestion zone where multiple instruments compete.",
            "Atenúa 2-4 dB con Q medio si la mezcla suena opaca o turbia.",
            "Attenuate 2-4 dB with a medium Q if the mix sounds muddy or congested."
        },
        {
            500.0, 2000.0, juce::Colour(0xFFF59E0B),
            "Medios", "Mids",
            "Definición armónica, carácter nasal (500-1kHz) y ataque de instrumentos.",
            "Harmonic definition, honky/nasal character (500-1kHz), and instrument body.",
            "El oído humano es muy sensible aquí; usa movimientos sutiles (±1.5 a 3 dB).",
            "Human hearing is highly sensitive here; prefer subtle moves (±1.5 to 3 dB)."
        },
        {
            2000.0, 6000.0, juce::Colour(0xFFEF4444),
            "Presencia", "Presence",
            "Claridad vocal, inteligibilidad de consonantes, ataque de púa y mordida de guitarras.",
            "Vocal clarity, consonant intelligibility, pick attack, and guitar bite.",
            "Realzar 3-4 kHz acerca la voz al frente; exceso produce fatiga auditiva.",
            "Boosting 3-4 kHz brings vocals forward; too much causes harshness and ear fatigue."
        },
        {
            6000.0, 12000.0, juce::Colour(0xFFEC4899),
            "Brillo / Sibilancia", "Brilliance / Sibilance",
            "Brillo de platillos, detalle acústico y sibilancia ('S', 'T') entre 5-8 kHz.",
            "Cymbal shimmer, acoustic detail, and vocal sibilance ('S', 'T') around 5-8 kHz.",
            "Si la voz tiene 'S' agresivas, usa un Bell estrecho (Q 4-8) en 6-7.5 kHz.",
            "If vocals have harsh 'S' sounds, apply a narrow Bell cut (Q 4-8) at 6-7.5 kHz."
        },
        {
            12000.0, 20000.0, juce::Colour(0xFF06B6D4),
            "Aire", "Air",
            "Sensación de espacio abierto, respiración y acabado Hi-Fi.",
            "Openness, breath, and Hi-Fi sheen.",
            "Un High Shelf suave (+1 a +3 dB desde 10-12 kHz) abre la mezcla sin dureza.",
            "A gentle High Shelf (+1 to +3 dB above 10-12 kHz) opens up the mix smoothly."
        }
    };
    return zones;
}

const std::vector<InstrumentGuide>& PedagogicalDatabase::getInstrumentGuides()
{
    static const std::vector<InstrumentGuide> guides = {
        {
            "none", "Sin guía (Libre)", "No Guide (Free)", {}
        },
        {
            "vocals", "Voz Principal", "Lead Vocals",
            {
                { 90.0, 0.0, 0.71, FilterType::LowCut, "Filtro Pasa-Altos", "High-Pass Filter",
                  "Elimina ruido de piso, pops y sub-graves innecesarios.", "Removes rumble, plosives, and sub-bass mud." },
                { 220.0, -2.5, 1.4, FilterType::Bell, "Limpieza de Barro", "Mud Cleanup",
                  "Reduce resonancia de pecho/cabina si suena encajonada.", "Reduces boxy chest/room resonance." },
                { 3200.0, 2.5, 1.2, FilterType::Bell, "Presencia Vocal", "Vocal Presence",
                  "Mejora inteligibilidad y coloca la voz delante de la mezcla.", "Boosts intelligibility and brings vocal forward." },
                { 6800.0, -3.0, 5.0, FilterType::Bell, "Control Sibilancia", "De-Essing Zone",
                  "Suaviza consonantes 'S' y 'Ch' agresivas.", "Tames harsh 'S' and 'T' sibilance." },
                { 12000.0, 2.0, 0.7, FilterType::HighShelf, "Aire y Brillo", "Air & Sheen",
                  "Añade respiración y detalle profesional.", "Adds breathiness and polished sheen." }
            }
        },
        {
            "kick", "Bombo", "Kick Drum",
            {
                { 30.0, 0.0, 0.71, FilterType::LowCut, "Sub-Rumble Cut", "Sub-Rumble Cut",
                  "Limpia frecuencias inaudibles por debajo de 30 Hz que consumen headroom.", "Clears inaudible sub-30 Hz energy eating headroom." },
                { 60.0, 3.0, 1.4, FilterType::Bell, "Peso / Punch", "Sub Weight / Punch",
                  "Refuerza la pegada fundamental del bombo.", "Reinforces the fundamental thump of the kick." },
                { 350.0, -4.0, 1.8, FilterType::Bell, "Quitar Cartón", "Remove Boxiness",
                  "Elimina el sonido hueco o acartonado típico del bombo.", "Removes hollow, cardboard-like resonance." },
                { 3500.0, 2.5, 1.5, FilterType::Bell, "Ataque del Mazo", "Beater Click",
                  "Define el golpe para que el bombo se escuche en parlantes pequeños.", "Defines beater attack so kick translates on small speakers." }
            }
        },
        {
            "snare", "Caja / Redoblante", "Snare Drum",
            {
                { 100.0, 0.0, 0.71, FilterType::LowCut, "Limpieza Graves", "Low-End Cleanup",
                  "Evita choque con el bombo y el bajo.", "Prevents bleed and clash with kick and bass." },
                { 200.0, 2.5, 1.5, FilterType::Bell, "Cuerpo", "Body / Fundamental",
                  "Da peso y solidez al golpe de la caja.", "Adds weight and punch to the snare fundamental." },
                { 600.0, -3.0, 2.0, FilterType::Bell, "Control de Aro", "Boxy / Ring Control",
                  "Reduce resonancias metálicas o huecas.", "Tames hollow or ringing overtones." },
                { 5000.0, 3.0, 1.1, FilterType::HighShelf, "Snap / Bordonera", "Crack & Snare Wires",
                  "Resalta el crujido de la bordonera y el ataque.", "Highlights snare wire crispness and crack." }
            }
        },
        {
            "bass", "Bajo Eléctrico / Synth", "Bass Guitar / Synth",
            {
                { 35.0, 0.0, 0.71, FilterType::LowCut, "Control Sub", "Sub Control",
                  "Deja espacio limpio para el sub del bombo.", "Keeps sub-35 Hz tidy for headroom." },
                { 90.0, 2.0, 1.2, FilterType::Bell, "Fundamentales", "Fundamental Weight",
                  "Da solidez en los graves.", "Solidifies low-end foundation." },
                { 250.0, -2.5, 1.6, FilterType::Bell, "Descongestionar", "De-Mud",
                  "Evita que el bajo tape las guitarras y la voz.", "Prevents bass from masking guitars and vocals." },
                { 900.0, 2.5, 1.4, FilterType::Bell, "Definición / Dedos", "Growl & Definition",
                  "Hace audible la línea de bajo en móviles y laptops.", "Helps bassline cut through on small speakers." }
            }
        },
        {
            "acoustic_guitar", "Guitarra Acústica", "Acoustic Guitar",
            {
                { 95.0, 0.0, 0.71, FilterType::LowCut, "Limpiar Cuerpo Grave", "Remove Boominess",
                  "Elimina resonancia de la caja acústica.", "Removes unwanted acoustic body boom." },
                { 200.0, -3.0, 1.8, FilterType::Bell, "Control de Resonancia", "Body Resonance",
                  "Atenúa notas graves que suenan demasiado fuertes.", "Tames overly loud resonant low notes." },
                { 3500.0, 2.0, 1.3, FilterType::Bell, "Ataque de Púa", "Pick / String Detail",
                  "Aporta articulación en rasgueos y arpegios.", "Adds articulation to strumming and picking." },
                { 10000.0, 2.5, 0.7, FilterType::HighShelf, "Brillo Natural", "Sparkle & Air",
                  "Realza el brillo metálico de las cuerdas.", "Brings out natural string shimmer." }
            }
        },
        {
            "master", "Master Bus", "Master Bus",
            {
                { 28.0, 0.0, 0.71, FilterType::LowCut, "Sub-Sonic HPF", "Sub-Sonic Cleanup",
                  "Limpia energía DC y sub-sónica imperceptible.", "Removes DC offset and sub-sonic rumble." },
                { 280.0, -1.0, 0.9, FilterType::Bell, "Claridad de Mezcla", "Mix Clarity",
                  "Pequeño recorte ancho para abrir los medios.", "Gentle wide dip to open up the midrange." },
                { 10000.0, 1.0, 0.65, FilterType::HighShelf, "Brillo Master", "Mastering Sheen",
                  "Toque sutil de aire para acabado comercial.", "Subtle air lift for commercial polish." }
            }
        }
    };
    return guides;
}

const FrequencyZone* PedagogicalDatabase::findZoneForFrequency(double freqHz)
{
    for (const auto& z : getFrequencyZones())
    {
        if (freqHz >= z.minHz && freqHz <= z.maxHz)
            return &z;
    }
    return &getFrequencyZones().back();
}

std::string PedagogicalDatabase::getFilterTypeExplanation(FilterType type, Language lang)
{
    const bool es = (lang == Language::ES);
    switch (type)
    {
        case FilterType::Bell:
            return es ? "Bell (Campana): Realza o atenúa alrededor de una frecuencia central. El ancho lo controla el parámetro Q."
                      : "Bell: Boosts or cuts around a center frequency. Bandwidth is controlled by the Q parameter.";
        case FilterType::LowShelf:
            return es ? "Low Shelf: Realza o atenúa todas las frecuencias por debajo del punto de corte de forma uniforme."
                      : "Low Shelf: Uniformly boosts or cuts all frequencies below the cutoff frequency.";
        case FilterType::HighShelf:
            return es ? "High Shelf: Realza o atenúa todas las frecuencias por encima del punto de corte (ideal para brillo/aire)."
                      : "High Shelf: Uniformly boosts or cuts all frequencies above the cutoff (great for brilliance/air).";
        case FilterType::LowCut:
            return es ? "Low Cut (HPF): Atenúa progresivamente los graves debajo del corte. La pendiente (dB/oct) define qué tan agresivo es."
                      : "Low Cut (HPF): Progressively attenuates lows below cutoff. Slope (dB/oct) sets steepness.";
        case FilterType::HighCut:
            return es ? "High Cut (LPF): Atenúa los agudos por encima del corte. Útil para controlar asperezas o crear efectos lo-fi."
                      : "High Cut (LPF): Attenuates highs above cutoff. Useful for taming harshness or lo-fi effects.";
        case FilterType::Notch:
            return es ? "Notch (Muesca): Corte quirúrgico muy profundo para eliminar zumbidos (50/60 Hz) o acoples."
                      : "Notch: Deep surgical cut to remove hum (50/60 Hz), whistle, or feedback resonances.";
        case FilterType::BandPass:
            return es ? "Band Pass: Solo deja pasar la banda seleccionada. Excelente para efectos telefónicos o aislar rangos."
                      : "Band Pass: Passes only the selected frequency band. Great for telephone FX or isolating ranges.";
        case FilterType::TiltShelf:
            return es ? "Tilt Shelf: Pivota el espectro en la frecuencia elegida: sube agudos y baja graves (o viceversa)."
                      : "Tilt Shelf: Pivots the spectrum around the center frequency: boosts highs while cutting lows (or vice versa).";
        case FilterType::FlatTilt:
            return es ? "Flat Tilt: Inclinación tonal ultra suave y musical sobre todo el espectro audible."
                      : "Flat Tilt: Ultra-smooth, musical tonal tilt across the entire audible spectrum.";
        default:
            return "";
    }
}

std::string PedagogicalDatabase::getQExplanation(double q, Language lang)
{
    const bool es = (lang == Language::ES);
    if (q < 0.7)
        return es ? "Q ancho (< 0.7): Moldeo tonal musical y transparente, afecta varias octavas."
                  : "Wide Q (< 0.7): Musical, transparent tonal shaping spanning multiple octaves.";
    if (q <= 3.0)
        return es ? "Q medio (0.7 - 3.0): Ideal para esculpir presencia, cuerpo o limpiar barro."
                  : "Medium Q (0.7 - 3.0): Ideal for sculpting presence, warmth, or cleaning up mud.";
    return es ? "Q estrecho (> 3.0): Uso quirúrgico para cazar resonancias molestas sin afectar notas vecinas."
              : "Narrow Q (> 3.0): Surgical precision for taming harsh resonances without coloring neighbors.";
}

std::string PedagogicalDatabase::getSlopeExplanation(FilterSlope slope, Language lang)
{
    const bool es = (lang == Language::ES);
    switch (slope)
    {
        case FilterSlope::Slope6dB:
            return es ? "6 dB/oct: Pendiente muy suave y natural, mínimo cambio de fase."
                      : "6 dB/oct: Very gentle, natural roll-off with minimal phase shift.";
        case FilterSlope::Slope12dB:
            return es ? "12 dB/oct: Estándar musical equilibrado para Low/High Cut."
                      : "12 dB/oct: Balanced musical standard for Low/High Cut.";
        case FilterSlope::Slope18dB:
        case FilterSlope::Slope24dB:
            return es ? "18-24 dB/oct: Corte firme para limpiar sub-graves en voces, guitarras y bombos."
                      : "18-24 dB/oct: Firm roll-off for cleaning sub-bass on vocals, guitars, and kicks.";
        case FilterSlope::Slope36dB:
        case FilterSlope::Slope48dB:
            return es ? "36-48 dB/oct: Corte tipo 'brickwall' muy pronunciado. Úsalo con cuidado cerca de la fundamental."
                      : "36-48 dB/oct: Steep brickwall-style cut. Use carefully near fundamental notes to avoid ringing.";
        default:
            return "";
    }
}

std::string PedagogicalDatabase::getOversamplingExplanation(OversamplingFactor factor, Language lang)
{
    const bool es = (lang == Language::ES);
    switch (factor)
    {
        case OversamplingFactor::x1:
            return es ? "1x (Compensado): Usa filtros Vicanek sin cramping en Nyquist. Mínimo consumo de CPU y latencia cero."
                      : "1x (Matched): Uses Vicanek cramping-free filters near Nyquist. Lowest CPU and zero latency.";
        case OversamplingFactor::x2:
            return es ? "2x Anti-Aliasing: Duplica la frecuencia de muestreo interna con filtros IIR polifásicos, eliminando aliasing y deformación en agudos."
                      : "2x Anti-Aliasing: Doubles internal sample rate via polyphase IIR filters, preventing aliasing and high-end cramping.";
        case OversamplingFactor::x4:
            return es ? "4x Anti-Aliasing: Precisión de masterización en agudos extremos (10-20 kHz) y automatizaciones rápidas."
                      : "4x Anti-Aliasing: Mastering-grade precision at extreme highs (10-20 kHz) and fast parameter automation.";
        case OversamplingFactor::x8:
            return es ? "8x Anti-Aliasing: Máxima pureza espectral sin aliasing. Ideal para mezcla/mastering exigente (mayor CPU)."
                      : "8x Anti-Aliasing: Maximum spectral purity with zero aliasing. Ideal for critical mastering (higher CPU).";
        default:
            return "";
    }
}

std::string PedagogicalDatabase::getStereoExplanation(StereoPlacement stereo, Language lang)
{
    const bool es = (lang == Language::ES);
    switch (stereo)
    {
        case StereoPlacement::Stereo:
            return es ? "Stereo (L+R): Procesa ambos canales por igual." : "Stereo (L+R): Processes both channels identically.";
        case StereoPlacement::Left:
            return es ? "Left (L): Solo afecta el canal izquierdo." : "Left (L): Affects only the left channel.";
        case StereoPlacement::Right:
            return es ? "Right (R): Solo afecta el canal derecho." : "Right (R): Affects only the right channel.";
        case StereoPlacement::Mid:
            return es ? "Mid (Centro): Ecualiza solo la información mono central (voz, bombo, bajo)."
                      : "Mid (Center): EQs only center mono information (vocals, kick, bass).";
        case StereoPlacement::Side:
            return es ? "Side (Laterales): Ecualiza solo la amplitud estéreo (reverbs, guitarras dobladas, aire)."
                      : "Side (Sides): EQs only stereo width information (reverbs, wide guitars, air).";
        default:
            return "";
    }
}

std::string PedagogicalDatabase::frequencyToNoteName(double freqHz)
{
    if (freqHz <= 0.0)
        return "--";

    static const std::array<const char*, 12> noteNames = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };

    const double midiFloat = 69.0 + 12.0 * std::log2(freqHz / 440.0);
    const int midi = static_cast<int>(std::round(midiFloat));
    const int cents = static_cast<int>(std::round((midiFloat - midi) * 100.0));
    const int noteIdx = ((midi % 12) + 12) % 12;
    const int octave = (midi / 12) - 1;

    std::ostringstream oss;
    oss << noteNames[static_cast<size_t>(noteIdx)] << octave;
    if (cents != 0)
        oss << (cents > 0 ? " +" : " ") << cents << "c";
    return oss.str();
}

} // namespace openproeq::pedagogy
