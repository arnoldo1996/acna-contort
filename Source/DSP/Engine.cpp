#include "DSP/Engine.h"

#include <cmath>

namespace contort
{

namespace
{
inline float clampf (float x, float lo, float hi) noexcept
{
    return x < lo ? lo : (x > hi ? hi : x);
}

inline float finiteOrZero (float x) noexcept
{
    return std::isfinite (x) ? x : 0.0f;
}

inline float fastPow2 (float octaves) noexcept
{
    return std::exp2 (octaves);
}
} // namespace

//==============================================================================
int ContortEngine::factorForIndex (int index)
{
    static constexpr int factors[] { 1, 2, 4, 8 };
    return factors[juce::jlimit (0, 3, index)];
}

ContortEngine::ContortEngine (int newIndex)
    : oversampleIndex (juce::jlimit (0, 3, newIndex)),
      factor (factorForIndex (oversampleIndex))
{
    stages = 0;
    while ((1 << stages) < factor)
        ++stages;
}

ContortEngine::~ContortEngine() = default;

//==============================================================================
void ContortEngine::Biquad::setLowPass (double sr, double hz, double q) noexcept
{
    const double w = 2.0 * juce::MathConstants<double>::pi
                     * juce::jlimit (10.0, sr * 0.49, hz) / sr;
    const double cw = std::cos (w), sw = std::sin (w);
    const double alpha = sw / (2.0 * juce::jmax (0.05, q));
    const double a0 = 1.0 + alpha;

    b0 = (float) (((1.0 - cw) * 0.5) / a0);
    b1 = (float) ((1.0 - cw) / a0);
    b2 = b0;
    a1 = (float) ((-2.0 * cw) / a0);
    a2 = (float) ((1.0 - alpha) / a0);
}

void ContortEngine::Biquad::setHighPass (double sr, double hz, double q) noexcept
{
    const double w = 2.0 * juce::MathConstants<double>::pi
                     * juce::jlimit (10.0, sr * 0.49, hz) / sr;
    const double cw = std::cos (w), sw = std::sin (w);
    const double alpha = sw / (2.0 * juce::jmax (0.05, q));
    const double a0 = 1.0 + alpha;

    b0 = (float) (((1.0 + cw) * 0.5) / a0);
    b1 = (float) ((-(1.0 + cw)) / a0);
    b2 = b0;
    a1 = (float) ((-2.0 * cw) / a0);
    a2 = (float) ((1.0 - alpha) / a0);
}

//==============================================================================
void ContortEngine::ChannelRuntime::reset() noexcept
{
    shaper1.reset();
    shaper2.reset();
    tone.reset();
    dcX = dcY = 0.0f;
    fbState = 0.0f;
    fastEnv = slowEnv = 0.0f;
    enabled = 1.0f;
}

void ContortEngine::setupSmoothing (double rate)
{
    for (auto& band : bands)
        for (auto& ch : band.ch)
        {
            ch.drive.prepare (rate, 0.012);
            ch.bias.prepare (rate, 0.012);
            ch.feedback.prepare (rate, 0.015);
            ch.mix.prepare (rate, 0.02);
            ch.output.prepare (rate, 0.02);
            ch.toneHz.prepare (rate, 0.012);
            ch.chaosDepth.prepare (rate, 0.02);
        }

    globalMix.prepare (baseSampleRate, kSmoothingSecs);
    globalOutput.prepare (baseSampleRate, kSmoothingSecs);
    globalWidth.prepare (baseSampleRate, kSmoothingSecs);

    limiterRelease = 1.0f - std::exp (-1.0f / (float) juce::jmax (1.0, baseSampleRate * 0.12));
    modeFadeStep = 1.0f / (float) juce::jmax (1.0, baseSampleRate * 0.02);
}

void ContortEngine::prepare (double sampleRate, int maxBlockSize, int numChannels)
{
    juce::ignoreUnused (numChannels);

    baseSampleRate = sampleRate > 0.0 ? sampleRate : 48000.0;
    oversampledRate = baseSampleRate * (double) factor;
    maxBlock = juce::jmax (16, maxBlockSize);
    xLowHz = -1.0f;
    xHighHz = -1.0f;

    if (stages > 0)
    {
        oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
            2, stages, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
            true, false);
        oversampler->initProcessing ((size_t) maxBlock);
    }
    else
    {
        oversampler.reset();
    }

    dryBuffer.setSize (2, maxBlock, false, false, true);
    setupSmoothing (oversampledRate);

    chaosA.prepare (baseSampleRate);
    chaosB.prepare (baseSampleRate);
    chaosB.reset (7919);

    controlCountdown = 0;
    reset();
}

void ContortEngine::reset()
{
    if (oversampler != nullptr)
        oversampler->reset();

    for (auto& band : bands)
    {
        for (auto& ch : band.ch)
            ch.reset();

        band.accum = 0.0f;
        band.samples = 0;
        band.energy = 0.0f;
    }

    for (int ch = 0; ch < 2; ++ch)
    {
        lp1[ch].reset(); lp2[ch].reset();
        hp1[ch].reset(); hp2[ch].reset();
        peakMeter[ch] = 0.0f;
    }

    for (auto& b : bands)
        for (auto& ch : b.ch)
        {
            ch.drive.set (1.0f);
            ch.bias.set (0.0f);
            ch.feedback.set (0.0f);
            ch.mix.set (1.0f);
            ch.output.set (1.0f);
            ch.toneHz.set (6000.0f);
            ch.chaosDepth.set (0.2f);

            ch.driveTarget = 1.0f;
            ch.biasTarget = 0.0f;
            ch.feedbackTarget = 0.0f;
            ch.mixTarget = 1.0f;
            ch.outputTarget = 1.0f;
            ch.toneTarget = 6000.0f;
            ch.chaosTarget = 0.2f;
        }

    globalMix.set (1.0f);
    globalOutput.set (1.0f);
    globalWidth.set (1.0f);
    limiterGain = 1.0f;
    transientMeter = 0.0f;
    chaosXOut = chaosYOut = 0.0f;
    modWidth = 0.0f;
    renderedMode = -1;
    modeFade = 0.0f;
}

int ContortEngine::getLatencySamples() const
{
    return oversampler != nullptr
             ? (int) std::lround (oversampler->getLatencyInSamples())
             : 0;
}

int ContortEngine::getOversampleFactor() const { return factor; }
float ContortEngine::getBandEnergy (int band) const
{
    return bands[juce::jlimit (0, kNumBands - 1, band)].energy;
}
float ContortEngine::getTransient() const { return transientMeter; }
float ContortEngine::getPeak (int channel) const { return peakMeter[juce::jlimit (0, 1, channel)]; }
float ContortEngine::getChaosX() const { return chaosXOut; }
float ContortEngine::getChaosY() const { return chaosYOut; }

//==============================================================================
void ContortEngine::updateCrossover (double rate, float low, float high)
{
    high = juce::jmax (high, low * 1.5f);

    if (xLowHz < 0.0f || xHighHz < 0.0f)
    {
        xLowHz = low;
        xHighHz = high;
    }
    else
    {
        // Move the filter frequencies rather than snapping them, so dragging a
        // crossover handle never produces a click.
        xLowHz += 0.12f * (low - xLowHz);
        xHighHz += 0.12f * (high - xHighHz);
    }

    constexpr double q = 0.70710678118654752;

    for (int ch = 0; ch < 2; ++ch)
    {
        lp1[ch].setLowPass (rate, xLowHz, q);
        lp2[ch].setLowPass (rate, xLowHz, q);
        hp1[ch].setHighPass (rate, xHighHz, q);
        hp2[ch].setHighPass (rate, xHighHz, q);
    }
}

void ContortEngine::updateControl (double rate, const Snapshot& s)
{
    const float dt = (float) (32.0 / baseSampleRate);

    chaosA.setSystem (s.chaos.system);
    chaosB.setSystem (s.chaos.system);
    chaosA.setRate (s.chaos.rate);
    chaosB.setRate (s.chaos.rate * 1.013f);
    chaosA.advance (dt);
    chaosB.advance (dt);

    const float spread = clampf (s.chaos.spread, 0.0f, 1.0f);

    for (int ch = 0; ch < 2; ++ch)
    {
        const float bx = ch == 0 ? chaosA.x() : chaosB.x();
        const float by = ch == 0 ? chaosA.y() : chaosB.y();
        modX[ch] = chaosA.x() * (1.0f - spread) + bx * spread;
        modY[ch] = chaosA.y() * (1.0f - spread) + by * spread;

        float drive = 0.0f, bias = 0.0f, fb = 0.0f, tone = 0.0f, mix = 0.0f, width = 0.0f;

        auto route = [&] (int dest, float amount)
        {
            switch (dest)
            {
                case dDrive:    drive += amount * 18.0f; break;
                case dBias:     bias  += amount * 0.55f; break;
                case dFeedback: fb    += amount * 0.55f; break;
                case dTone:     tone  += amount * 2.0f;  break;
                case dMix:      mix   += amount * 0.5f;  break;
                case dWidth:    width += amount * 1.0f;  break;
                default: break;
            }
        };

        route (s.chaos.destX, modX[ch] * s.chaos.depthX);
        route (s.chaos.destY, modY[ch] * s.chaos.depthY);

        modDriveDb[ch] = drive;
        modBias[ch] = bias;
        modFeedback[ch] = fb;
        modToneOct[ch] = tone;
        modMix[ch] = mix;
        modWidth = ch == 0 ? width : modWidth;
    }

    chaosXOut = modX[0];
    chaosYOut = modY[0];

    updateCrossover (rate, s.g.xLow, s.g.xHigh);

    // Band targets are applied every control tick and smoothed per sample.
    for (int b = 0; b < kNumBands; ++b)
    {
        const auto& bp = s.bands[(size_t) b];
        auto& band = bands[(size_t) b];

        const float speed = clampf (bp.speed, 0.0f, 1.0f);
        const float fastTime = 0.00035f + 0.012f * speed;
        const float slowTime = fastTime * 11.0f;

        band.fastA = 1.0f - std::exp (-1.0f / (float) juce::jmax (1.0, rate * fastTime));
        band.fastR = 1.0f - std::exp (-1.0f / (float) juce::jmax (1.0, rate * fastTime * 3.0f));
        band.slowA = 1.0f - std::exp (-1.0f / (float) juce::jmax (1.0, rate * slowTime));
        band.slowR = 1.0f - std::exp (-1.0f / (float) juce::jmax (1.0, rate * slowTime * 2.5f));

        const float chaosAmt = clampf (bp.chaos, 0.0f, 1.0f);
        const float baseDrive = juce::Decibels::decibelsToGain (bp.driveDb);

        for (int ch = 0; ch < 2; ++ch)
        {
            auto& rt = band.ch[ch];
            const float dMod = modDriveDb[ch] * chaosAmt;
            const float bMod = modBias[ch] * chaosAmt;

            rt.driveTarget = baseDrive * fastPow2 (dMod / 6.0f);
            rt.biasTarget = clampf (bp.bias + bMod, -1.5f, 1.5f);
            rt.feedbackTarget = clampf (bp.feedback + modFeedback[ch] * chaosAmt, 0.0f, 1.0f);
            rt.mixTarget = clampf (bp.mix + modMix[ch] * chaosAmt, 0.0f, 1.0f);
            rt.outputTarget = juce::Decibels::decibelsToGain (bp.outputDb);

            const float maxTone = (float) juce::jmin (20000.0, oversampledRate * 0.45);
            rt.toneTarget = clampf (bp.toneHz * fastPow2 (modToneOct[ch] * chaosAmt),
                                    60.0f, maxTone);
            rt.chaosTarget = chaosAmt;
            rt.toneHz.process (rt.toneTarget);
            rt.tone.setLowPass (rate, rt.toneHz.value, 0.70710678);
        }
    }
}

//==============================================================================
void ContortEngine::processOversampled (float* const* channels, int numSamples,
                                       double rate, const Snapshot& s)
{
    bool anySolo = false;
    for (const auto& b : s.bands)
        anySolo = anySolo || b.solo;

    const bool single = s.g.mode == 0;
    const int interval = juce::jmax (1, 32 * factor);    const float enableCoeff = 1.0f - std::exp (-1.0f / (float) juce::jmax (1.0, rate * 0.008));

    float blockTransient = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        if (--controlCountdown <= 0)
        {
            updateControl (rate, s);
            controlCountdown = interval;
        }

        const float x0 = channels[0][i];
        const float x1 = channels[1][i];

        float low[2] { 0.0f, 0.0f };
        float mid[2] { x0, x1 };
        float high[2] { 0.0f, 0.0f };

        if (! single)
        {
            const float in[2] { x0, x1 };
            for (int ch = 0; ch < 2; ++ch)
            {
                low[ch] = lp2[ch].process (lp1[ch].process (in[ch]));
                high[ch] = hp2[ch].process (hp1[ch].process (in[ch]));
                mid[ch] = in[ch] - low[ch] - high[ch];
            }
        }

        float outL = 0.0f, outR = 0.0f;

        const int lastBand = single ? 1 : kNumBands;

        for (int b = 0; b < lastBand; ++b)
        {
            const auto& bp = s.bands[(size_t) b];
            auto& band = bands[(size_t) b];

            const bool active = bp.enabled && (! anySolo || bp.solo);
            const float enableTarget = active ? 1.0f : 0.0f;

            const float character = clampf (bp.character, 0.0f, 1.0f);
            const float x2 = bp.x2 ? 1.0f : 0.0f;
            const int circuit = juce::jlimit (0, kNumCircuits - 1, bp.circuit);
            const float morph = clampf (bp.morph, 0.0f, 1.0f);

            float bandOut[2] { 0.0f, 0.0f };

            for (int ch = 0; ch < 2; ++ch)
            {
                auto& rt = band.ch[ch];

                float in = single ? (ch == 0 ? x0 : x1)
                                  : (b == 0 ? low[ch] : (b == 1 ? mid[ch] : high[ch]));

                const float bandIn = in;

                // ---- smoothed parameter state -----------------------------
                const float driveS = rt.drive.process (rt.driveTarget);
                const float biasS = rt.bias.process (rt.biasTarget);
                const float feedbackS = rt.feedback.process (rt.feedbackTarget);
                const float chaosNow = rt.chaosDepth.process (rt.chaosTarget);

                // ---- transient follower -----------------------------------
                const float ax = std::abs (bandIn);
                rt.fastEnv += (ax > rt.fastEnv ? band.fastA : band.fastR) * (ax - rt.fastEnv);
                rt.slowEnv += (ax > rt.slowEnv ? band.slowA : band.slowR) * (ax - rt.slowEnv);

                const float punch = clampf ((rt.fastEnv - rt.slowEnv) * 4.0f, 0.0f, 1.0f)
                                    * clampf (bp.punch, 0.0f, 1.0f);
                const float body = rt.slowEnv * clampf (bp.body, 0.0f, 1.0f);
                blockTransient = juce::jmax (blockTransient, punch);

                // ---- chaos injection --------------------------------------
                const float inject = clampf (s.chaos.inject, 0.0f, 1.0f) * chaosNow;
                if (inject > 0.0001f)
                    in *= 1.0f + inject * modX[ch] * 2.2f;

                // ---- drive stage ------------------------------------------
                const float drive = driveS
                                    * (1.0f + punch * 2.6f * (0.35f + character))
                                    * (1.0f + body * 0.7f);
                const float bias = biasS
                                   + punch * 0.5f * (1.0f - character)
                                   + body * 0.18f;

                const float fbGain = feedbackS * 1.6f;
                float x = in * drive + bias + rt.fbState * fbGain;

                if (! std::isfinite (x))
                    x = 0.0f;

                float y = rt.shaper1.process (circuit, x, morph);

                if (x2 > 0.5f)
                    y = rt.shaper2.process (circuit, y * 0.72f + bias * 0.5f, morph);

                // ---- DC block + tone --------------------------------------
                const float dc = y - rt.dcX + 0.997f * rt.dcY;
                rt.dcX = y;
                rt.dcY = finiteOrZero (dc);
                y = rt.dcY;

                const float toneLp = rt.tone.process (y);
                rt.fbState = clampf (toneLp, -3.0f, 3.0f) * 0.72f;

                // ---- wet/dry + trim ---------------------------------------
                const float mix = clampf (rt.mix.process (rt.mixTarget), 0.0f, 1.0f);
                const float outGain = rt.output.process (rt.outputTarget);
                const float autoG = s.g.autoGain
                                      ? 1.0f / std::sqrt (1.0f + driveS * 0.7f)
                                      : 1.0f;
                float out = (bandIn * (1.0f - mix) + toneLp * mix) * outGain * autoG;

                rt.enabled += (enableTarget - rt.enabled) * enableCoeff;
                out *= rt.enabled;

                bandOut[ch] = finiteOrZero (out);
            }

            outL += bandOut[0];
            outR += bandOut[1];

            band.accum += bandOut[0] * bandOut[0] + bandOut[1] * bandOut[1];
            band.samples += 2;
        }

        channels[0][i] = outL;
        channels[1][i] = outR;
    }

    transientMeter = juce::jmax (blockTransient, transientMeter * 0.78f);
}

//==============================================================================
void ContortEngine::process (juce::AudioBuffer<float>& buffer, const Snapshot& s)
{
    const int n = buffer.getNumSamples();
    if (n <= 0 || buffer.getNumChannels() < 2)
        return;

    dryBuffer.setSize (2, n, false, false, true);
    for (int ch = 0; ch < 2; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, n);

    if (s.g.mode != renderedMode)
    {
        renderedMode = s.g.mode;
        modeFade = 0.0f;
    }

    // ---- main processing --------------------------------------------------
    if (oversampler != nullptr)
    {
        juce::dsp::AudioBlock<float> block (buffer);
        auto up = oversampler->processSamplesUp (block);
        float* chans[2] { up.getChannelPointer (0), up.getChannelPointer (1) };
        processOversampled (chans, (int) up.getNumSamples(), oversampledRate, s);
        oversampler->processSamplesDown (block);
    }
    else
    {
        float* chans[2] { buffer.getWritePointer (0), buffer.getWritePointer (1) };
        processOversampled (chans, n, baseSampleRate, s);
    }

    // ---- width, global mix, output, limiter -------------------------------
    const float gMixTarget = clampf (s.g.mix, 0.0f, 1.0f);
    const float gOutTarget = juce::Decibels::decibelsToGain (s.g.outputDb);
    const float gWidthTarget = clampf (s.g.width + modWidth, 0.0f, 2.0f);

    float newPeak[2] { 0.0f, 0.0f };

    for (int i = 0; i < n; ++i)
    {
        float l = buffer.getSample (0, i);
        float r = buffer.getSample (1, i);
        const float dryL = dryBuffer.getSample (0, i);
        const float dryR = dryBuffer.getSample (1, i);

        const float gMix = globalMix.process (gMixTarget);
        const float gOut = globalOutput.process (gOutTarget);
        const float width = globalWidth.process (gWidthTarget);

        l = dryL + (l - dryL) * gMix;
        r = dryR + (r - dryR) * gMix;

        if (modeFade < 1.0f)
        {
            l = dryL + (l - dryL) * modeFade;
            r = dryR + (r - dryR) * modeFade;
            modeFade = juce::jmin (1.0f, modeFade + modeFadeStep);
        }

        const float mid = 0.5f * (l + r);
        const float side = 0.5f * (l - r) * width;
        l = (mid + side) * gOut;
        r = (mid - side) * gOut;

        if (s.g.limiter)
        {
            const float peak = juce::jmax (std::abs (l), std::abs (r));
            const float target = peak > 0.985f ? 0.985f / peak : 1.0f;

            if (target < limiterGain)
                limiterGain = target;               // instant attack: never overshoot
            else
                limiterGain += limiterRelease * (target - limiterGain);

            l *= limiterGain;
            r *= limiterGain;
        }
        else
        {
            limiterGain += limiterRelease * (1.0f - limiterGain);
        }

        l = finiteOrZero (l);
        r = finiteOrZero (r);

        buffer.setSample (0, i, l);
        buffer.setSample (1, i, r);

        newPeak[0] = juce::jmax (newPeak[0], std::abs (l));
        newPeak[1] = juce::jmax (newPeak[1], std::abs (r));
    }

    for (int ch = 0; ch < 2; ++ch)
        peakMeter[ch] = juce::jmax (newPeak[ch], peakMeter[ch] * 0.86f);

    for (auto& band : bands)
    {
        if (band.samples > 0)
        {
            const float rms = std::sqrt (band.accum / (float) band.samples);
            band.energy = juce::jmax (rms, band.energy * 0.72f);
            band.accum = 0.0f;
            band.samples = 0;
        }
    }
}

} // namespace contort
