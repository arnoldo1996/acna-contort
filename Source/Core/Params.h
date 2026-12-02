#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace contort
{
//==============================================================================
constexpr int    kNumBands       = 3;
constexpr int    kNumCircuits    = 16;
constexpr int    kNumChaosSystems = 8;
constexpr int    kMaxBlockSize   = 2048;
constexpr double kSmoothingSecs  = 0.02;
constexpr float  kMinDecibels    = -100.0f;
constexpr float  kDenormalGuard  = 1.0e-20f;

//==============================================================================
/** Drive circuits. Order is the user-facing order and is stored in presets. */
enum Circuit
{
    cTriode = 0, cPentode, cBjt, cFuzz, cJ201, cMosfet, cDiode, cLed,
    cOpAmp, cFold, cRectify, cCheby, cCrush, cWarp, cChua, cArc
};

const juce::StringArray& circuitNames();
juce::String circuitName (int circuit);

/** Chaos attractors. */
enum ChaosSystem
{
    chLorenz = 0, chRossler, chChua, chDuffing,
    chLogistic, chHenon, chIkeda, chTent
};

const juce::StringArray& chaosNames();
juce::String chaosName (int system);

/** Modulation destinations shared by both chaos routes. */
enum Dest
{
    dDrive = 0, dBias, dFeedback, dTone, dMix, dWidth, kNumDest
};

const juce::StringArray& destNames();
juce::String destName (int dest);

//==============================================================================
/** Immutable per-band settings copied from the APVTS for one block. */
struct BandSnapshot
{
    bool  enabled = true;
    bool  solo = false;
    bool  x2 = false;
    int   circuit = cTriode;
    float driveDb = 8.0f;
    float bias = 0.0f;          // -1..1
    float morph = 0.3f;         // 0..1
    float feedback = 0.0f;      // 0..1
    float toneHz = 6000.0f;
    float punch = 0.2f;         // 0..1
    float body = 0.3f;          // 0..1
    float speed = 0.3f;         // 0..1
    float character = 0.5f;     // 0..1 (even vs odd attack emphasis)
    float mix = 1.0f;           // 0..1
    float outputDb = 0.0f;
    float chaos = 0.2f;         // 0..1 per-band chaos depth
};

struct GlobalSnapshot
{
    int   mode = 1;             // 0 = single, 1 = three-band
    float mix = 1.0f;
    float outputDb = 0.0f;
    float width = 1.0f;         // 0..2
    int   oversample = 2;       // index: 1x, 2x, 4x, 8x
    bool  limiter = true;
    bool  autoGain = true;
    float xLow = 250.0f;
    float xHigh = 3200.0f;
};

struct ChaosSnapshot
{
    int   system = chLorenz;
    float rate = 0.4f;          // Hz-ish speed
    float depthX = 0.35f;
    int   destX = dBias;
    float depthY = 0.0f;
    int   destY = dFeedback;
    float inject = 0.0f;
    float spread = 0.3f;
};

struct Snapshot
{
    GlobalSnapshot g;
    BandSnapshot   bands[kNumBands];
    ChaosSnapshot  chaos;
};

//==============================================================================
enum GlobalParam
{
    gMode = 0, gMix, gOutput, gWidth, gOversample, gLimiter, gAutoGain,
    gXLow, gXHigh, gTheme, kNumGlobalParams
};

enum ChaosParam
{
    chSystem = 0, chRate, chDepthX, chDestX, chDepthY, chDestY,
    chInject, chSpread, kNumChaosParams
};

enum BandParam
{
    bpOn = 0, bpSolo, bpX2, bpCircuit, bpDrive, bpBias, bpMorph, bpFeedback,
    bpTone, bpPunch, bpBody, bpSpeed, bpCharacter, bpMix, bpOutput, bpChaos,
    kNumBandParams
};

//==============================================================================
juce::String bandId (int bandIndex, const juce::String& suffix);

struct BandHandles
{
    std::array<std::atomic<float>*, kNumBandParams> p{};
    std::atomic<float>& operator[] (int i) { return *p[(size_t) i]; }
    const std::atomic<float>& operator[] (int i) const { return *p[(size_t) i]; }
};

struct ParamHandles
{
    std::array<std::atomic<float>*, kNumGlobalParams> g{};
    std::array<std::atomic<float>*, kNumChaosParams>  c{};
    std::array<BandHandles, kNumBands>                b{};

    void build (juce::AudioProcessorValueTreeState& apvts);
    std::atomic<float>* global (int i) const noexcept { return g[(size_t) i]; }
    std::atomic<float>* chaos  (int i) const noexcept { return c[(size_t) i]; }
};

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

} // namespace contort
