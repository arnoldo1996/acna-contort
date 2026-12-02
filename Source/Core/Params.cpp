#include "Core/Params.h"
#include <cmath>

namespace contort
{

//==============================================================================
const juce::StringArray& circuitNames()
{
    static const juce::StringArray names {
        "Triode", "Pentode", "BJT Class A", "Fuzz", "J201 FET", "MOSFET",
        "Diode", "LED", "Op-Amp", "Fold", "Rectify", "Chebyshev",
        "Crush", "Warp", "Chua", "Arc"
    };
    return names;
}

juce::String circuitName (int circuit)
{
    return circuitNames()[juce::jlimit (0, kNumCircuits - 1, circuit)];
}

const juce::StringArray& chaosNames()
{
    static const juce::StringArray names {
        "Lorenz", "Rossler", "Chua", "Duffing",
        "Logistic", "Henon", "Ikeda", "Tent"
    };
    return names;
}

juce::String chaosName (int system)
{
    return chaosNames()[juce::jlimit (0, kNumChaosSystems - 1, system)];
}

const juce::StringArray& destNames()
{
    static const juce::StringArray names { "Drive", "Bias", "Feedback", "Tone", "Mix", "Width" };
    return names;
}

juce::String destName (int dest)
{
    return destNames()[juce::jlimit (0, kNumDest - 1, dest)];
}

//==============================================================================
juce::String bandId (int bandIndex, const juce::String& suffix)
{
    return "b" + juce::String (bandIndex + 1) + suffix;
}

//==============================================================================
namespace
{
using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

juce::String pct (float v)
{
    return juce::String ((int) std::lround (v)) + "%";
}

juce::String signedPct (float v)
{
    const auto n = (int) std::lround (v);
    return (n > 0 ? "+" : "") + juce::String (n) + "%";
}

juce::String decibels (float v)
{
    return juce::String (v, 1) + " dB";
}

juce::String hertz (float v)
{
    if (v >= 1000.0f)
        return juce::String (v / 1000.0f, v < 10000.0f ? 2 : 1) + " kHz";
    return juce::String (juce::roundToInt (v)) + " Hz";
}

juce::String rateText (float v)
{
    return juce::String (v, v < 1.0f ? 2 : 1) + " Hz";
}

void addFloat (Layout& layout, const juce::String& id, const juce::String& name,
               juce::NormalisableRange<float> range, float def,
               std::function<juce::String (float, int)> toText)
{
    auto attrs = juce::AudioParameterFloatAttributes();
    if (toText != nullptr)
        attrs = attrs.withStringFromValueFunction (std::move (toText));

    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 },
                                                             name, range, def, attrs));
}

void addChoice (Layout& layout, const juce::String& id, const juce::String& name,
                const juce::StringArray& choices, int def)
{
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 },
                                                             name, choices, def));
}

void addBool (Layout& layout, const juce::String& id, const juce::String& name, bool def)
{
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 },
                                                           name, def));
}

} // namespace

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    Layout layout;

    // ---- global ------------------------------------------------------------
    addChoice (layout, "mode", "Processing Mode", { "Single", "3-Band" }, 1);
    addFloat  (layout, "mix", "Mix", { 0.0f, 100.0f, 0.1f }, 100.0f,
               [] (float v, int) { return pct (v); });
    addFloat  (layout, "output", "Output", { -24.0f, 12.0f, 0.1f }, 0.0f,
               [] (float v, int) { return decibels (v); });
    addFloat  (layout, "width", "Width", { 0.0f, 200.0f, 0.5f }, 100.0f,
               [] (float v, int) { return pct (v); });
    addChoice (layout, "oversample", "Oversampling", { "1x", "2x", "4x", "8x" }, 2);
    addBool   (layout, "limiter", "Output Limiter", true);
    addBool   (layout, "autoGain", "Auto Gain", true);
    addFloat  (layout, "xLow", "Low / Mid Crossover", { 40.0f, 1200.0f, 1.0f, 0.35f }, 250.0f,
               [] (float v, int) { return hertz (v); });
    addFloat  (layout, "xHigh", "Mid / High Crossover", { 800.0f, 18000.0f, 1.0f, 0.35f }, 3200.0f,
               [] (float v, int) { return hertz (v); });
    addChoice (layout, "theme", "Theme", { "Molten", "Volt", "Vapour", "Ember" }, 0);

    // ---- chaos -------------------------------------------------------------
    addChoice (layout, "chSystem", "Chaos System", chaosNames(), 0);
    addFloat  (layout, "chRate", "Chaos Rate", { 0.02f, 30.0f, 0.0f, 0.32f }, 0.4f,
               [] (float v, int) { return rateText (v); });
    addFloat  (layout, "chDepthX", "Chaos X Depth", { 0.0f, 100.0f, 0.1f }, 35.0f,
               [] (float v, int) { return pct (v); });
    addChoice (layout, "chDestX", "Chaos X Destination", destNames(), dBias);
    addFloat  (layout, "chDepthY", "Chaos Y Depth", { 0.0f, 100.0f, 0.1f }, 0.0f,
               [] (float v, int) { return pct (v); });
    addChoice (layout, "chDestY", "Chaos Y Destination", destNames(), dFeedback);
    addFloat  (layout, "chInject", "Chaos Injection", { 0.0f, 100.0f, 0.1f }, 0.0f,
               [] (float v, int) { return pct (v); });
    addFloat  (layout, "chSpread", "Chaos Spread", { 0.0f, 100.0f, 0.1f }, 30.0f,
               [] (float v, int) { return pct (v); });

    // ---- bands -------------------------------------------------------------
    // Musical starting points: warm low band, biting mid, airy high.
    struct Defaults
    {
        bool  on;
        int   circuit;
        float drive, bias, morph, feedback, tone, punch, body, speed, character, mix, output, chaos;
    };

    static const Defaults defaults[kNumBands] = {
        { true, cTriode,  6.0f,  0.0f, 28.0f,  8.0f,  4200.0f, 18.0f, 34.0f, 30.0f, 50.0f, 100.0f, 0.0f, 18.0f },
        { true, cJ201,   11.0f,  0.0f, 42.0f, 14.0f,  8600.0f, 34.0f, 26.0f, 34.0f, 56.0f, 100.0f, 0.0f, 32.0f },
        { true, cDiode,   8.0f,  0.0f, 35.0f, 10.0f, 14000.0f, 46.0f, 18.0f, 26.0f, 62.0f,  92.0f, 0.0f, 24.0f }
    };

    for (int b = 0; b < kNumBands; ++b)
    {
        const auto& d = defaults[(size_t) b];
        const auto n = juce::String (b + 1);
        const auto pre = "Band " + n + " ";

        addBool   (layout, bandId (b, "on"),   pre + "Enabled", d.on);
        addBool   (layout, bandId (b, "solo"), pre + "Solo", false);
        addBool   (layout, bandId (b, "x2"),   pre + "Second Stage", false);
        addChoice (layout, bandId (b, "circuit"), pre + "Circuit", circuitNames(), d.circuit);

        addFloat (layout, bandId (b, "drive"), pre + "Drive", { 0.0f, 40.0f, 0.1f, 0.7f }, d.drive,
                  [] (float v, int) { return decibels (v); });
        addFloat (layout, bandId (b, "bias"), pre + "Bias", { -100.0f, 100.0f, 0.1f }, d.bias,
                  [] (float v, int) { return signedPct (v); });
        addFloat (layout, bandId (b, "morph"), pre + "Morph", { 0.0f, 100.0f, 0.1f }, d.morph,
                  [] (float v, int) { return pct (v); });
        addFloat (layout, bandId (b, "feedback"), pre + "Feedback", { 0.0f, 100.0f, 0.1f }, d.feedback,
                  [] (float v, int) { return pct (v); });
        addFloat (layout, bandId (b, "tone"), pre + "Tone", { 200.0f, 18000.0f, 1.0f, 0.3f }, d.tone,
                  [] (float v, int) { return hertz (v); });
        addFloat (layout, bandId (b, "punch"), pre + "Punch", { 0.0f, 100.0f, 0.1f }, d.punch,
                  [] (float v, int) { return pct (v); });
        addFloat (layout, bandId (b, "body"), pre + "Body", { 0.0f, 100.0f, 0.1f }, d.body,
                  [] (float v, int) { return pct (v); });
        addFloat (layout, bandId (b, "speed"), pre + "Sculpt Speed", { 0.0f, 100.0f, 0.1f }, d.speed,
                  [] (float v, int) { return pct (v); });
        addFloat (layout, bandId (b, "character"), pre + "Character", { 0.0f, 100.0f, 0.1f }, d.character,
                  [] (float v, int) { return pct (v); });
        addFloat (layout, bandId (b, "mix"), pre + "Mix", { 0.0f, 100.0f, 0.1f }, d.mix,
                  [] (float v, int) { return pct (v); });
        addFloat (layout, bandId (b, "output"), pre + "Output", { -24.0f, 12.0f, 0.1f }, d.output,
                  [] (float v, int) { return decibels (v); });
        addFloat (layout, bandId (b, "chaos"), pre + "Chaos Depth", { 0.0f, 100.0f, 0.1f }, d.chaos,
                  [] (float v, int) { return pct (v); });
    }

    return layout;
}

//==============================================================================
void ParamHandles::build (juce::AudioProcessorValueTreeState& apvts)
{
    static const char* globalIds[] = {
        "mode", "mix", "output", "width", "oversample", "limiter", "autoGain",
        "xLow", "xHigh", "theme"
    };
    static const char* chaosIds[] = {
        "chSystem", "chRate", "chDepthX", "chDestX", "chDepthY", "chDestY",
        "chInject", "chSpread"
    };
    static const char* bandIds[] = {
        "on", "solo", "x2", "circuit", "drive", "bias", "morph", "feedback",
        "tone", "punch", "body", "speed", "character", "mix", "output", "chaos"
    };

    for (int i = 0; i < kNumGlobalParams; ++i)
        g[(size_t) i] = apvts.getRawParameterValue (globalIds[i]);

    for (int i = 0; i < kNumChaosParams; ++i)
        c[(size_t) i] = apvts.getRawParameterValue (chaosIds[i]);

    for (int band = 0; band < kNumBands; ++band)
        for (int i = 0; i < kNumBandParams; ++i)
            b[(size_t) band].p[(size_t) i] =
                apvts.getRawParameterValue (bandId (band, bandIds[i]));
}

} // namespace contort
