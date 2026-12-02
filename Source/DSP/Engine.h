#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <memory>

#include "Core/Params.h"
#include "Core/Chaos.h"
#include "DSP/Drive.h"

namespace contort
{

/**
    One complete processing engine at a fixed oversampling factor.

    Signal path per band:
        input -> transient follower -> chaos injection -> drive (ADAA)
              -> optional second stage -> DC block -> tone -> feedback
              -> wet/dry -> output trim

    Three bands are split with 4th-order Linkwitz-Riley filters; the mid band is
    the exact remainder, so at zero drive the three bands sum back to the input.
*/
class ContortEngine
{
public:
    explicit ContortEngine (int oversampleIndex);
    ~ContortEngine();

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    void process (juce::AudioBuffer<float>& buffer, const Snapshot& snapshot);

    int   getLatencySamples() const;
    int   getOversampleFactor() const;
    float getBandEnergy (int band) const;
    float getTransient() const;
    float getPeak (int channel) const;
    float getChaosX() const;
    float getChaosY() const;

    static int factorForIndex (int index);

private:
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void reset() noexcept { z1 = z2 = 0.0f; }
        void setLowPass (double sr, double hz, double q) noexcept;
        void setHighPass (double sr, double hz, double q) noexcept;

        forcedinline float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    struct Smoother
    {
        float value = 0.0f;
        float coeff = 0.2f;

        void prepare (double sr, double seconds) noexcept
        {
            coeff = 1.0f - std::exp (-1.0f / (float) juce::jmax (1.0,
                                        sr * juce::jmax (0.0001, seconds)));
        }

        void set (float v) noexcept { value = v; }
        forcedinline float process (float target) noexcept
        {
            value += coeff * (target - value);
            return value;
        }
    };

    struct ChannelRuntime
    {
        drive::Shaper shaper1, shaper2;
        Biquad tone;
        Smoother drive, bias, feedback, mix, output, toneHz, chaosDepth;

        float driveTarget = 1.0f;
        float biasTarget = 0.0f;
        float feedbackTarget = 0.0f;
        float mixTarget = 1.0f;
        float outputTarget = 1.0f;
        float toneTarget = 6000.0f;
        float chaosTarget = 0.2f;

        float dcX = 0.0f, dcY = 0.0f;
        float fbState = 0.0f;
        float fastEnv = 0.0f, slowEnv = 0.0f;
        float enabled = 1.0f;

        void reset() noexcept;
    };

    struct BandRuntime
    {
        ChannelRuntime ch[2];
        float accum = 0.0f;
        int   samples = 0;
        float energy = 0.0f;

        float fastA = 0.2f, fastR = 0.02f;
        float slowA = 0.02f, slowR = 0.002f;
    };

    //==========================================================================
    void processOversampled (float* const* channels, int numSamples, double rate,
                             const Snapshot& s);
    void updateControl (double rate, const Snapshot& s);
    void updateCrossover (double rate, float low, float high);
    void setupSmoothing (double rate);

    //==========================================================================
    int oversampleIndex = 0;
    int factor = 1;
    int stages = 0;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> dryBuffer;

    ChaosEngine chaosA, chaosB;

    Biquad lp1[2], lp2[2], hp1[2], hp2[2];
    float xLowHz = 250.0f, xHighHz = 3200.0f;

    BandRuntime bands[kNumBands];

    Smoother globalMix, globalOutput, globalWidth;

    double baseSampleRate = 48000.0;
    double oversampledRate = 48000.0;
    int    maxBlock = 512;
    int    controlCountdown = 0;

    float modX[2] { 0.0f, 0.0f };
    float modY[2] { 0.0f, 0.0f };
    float modDriveDb[2] {}, modBias[2] {}, modFeedback[2] {}, modToneOct[2] {}, modMix[2] {};
    float modWidth = 0.0f;

    float transientMeter = 0.0f;
    float peakMeter[2] { 0.0f, 0.0f };
    float chaosXOut = 0.0f, chaosYOut = 0.0f;

    float limiterGain = 1.0f;
    float limiterRelease = 0.05f;

    int   renderedMode = -1;
    float modeFade = 1.0f;
    float modeFadeStep = 0.001f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ContortEngine)
};

} // namespace contort
