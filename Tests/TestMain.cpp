#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <cstdio>
#include <vector>

#include "Core/Params.h"
#include "Core/Chaos.h"
#include "DSP/Drive.h"
#include "DSP/Engine.h"

using namespace contort;

static int failures = 0;

static void check (bool ok, const char* what, double detail = 0.0)
{
    std::printf ("%s  %s", ok ? "[ ok ]" : "[FAIL]", what);
    if (detail != 0.0)
        std::printf ("  (%.6f)", detail);
    std::printf ("\n");
    if (! ok)
        ++failures;
}

//==============================================================================
static void testTransferCurves()
{
    bool finite = true;
    bool bounded = true;
    double worst = 0.0;

    for (int c = 0; c < kNumCircuits; ++c)
    {
        for (float morph : { 0.0f, 0.35f, 0.7f, 1.0f })
        {
            drive::Shaper shaper;
            shaper.reset();

            for (int i = 0; i <= 4000; ++i)
            {
                const float x = -8.0f + 16.0f * (float) i / 4000.0f;
                const float y = shaper.process (c, x, morph);

                if (! std::isfinite (y))
                    finite = false;

                worst = juce::jmax (worst, (double) std::abs (y));
                if (std::abs (y) > 6.0f)
                    bounded = false;
            }
        }
    }

    check (finite, "all drive circuits produce finite output");
    check (bounded, "drive output stays inside a safe envelope", worst);
}

static void testAntiderivativeConsistency()
{
    double worst = 0.0;

    for (int c = 0; c < kNumCircuits; ++c)
    {
        if (! drive::usesADAA (c))
            continue;

        for (float m : { 0.0f, 0.5f, 1.0f })
        {
            for (int i = 0; i <= 500; ++i)
            {
                const float x = -3.0f + 6.0f * (float) i / 500.0f;
                const float h = 1.0e-3f;
                const float numeric = (drive::antiderivative (c, x + h, m)
                                       - drive::antiderivative (c, x - h, m)) / (2.0f * h);
                const float analytic = drive::shape (c, x, m);
                worst = juce::jmax (worst, (double) std::abs (numeric - analytic));
            }
        }
    }

    // Piecewise corners and the quantiser aside, the integrals must match the
    // waveshapes closely enough for ADAA to be meaningful.
    check (worst < 0.35, "antiderivatives match their waveshapes", worst);
}

//==============================================================================
static void testChaosBounded()
{
    bool finite = true;
    bool bounded = true;
    double worst = 0.0;

    for (int system = 0; system < kNumChaosSystems; ++system)
    {
        ChaosEngine engine;
        engine.prepare (48000.0);
        engine.setSystem (system);

        for (float rate : { 0.02f, 0.4f, 6.0f, 30.0f })
        {
            engine.setRate (rate);
            for (int i = 0; i < 4000; ++i)
            {
                engine.advance (32.0f / 48000.0f);

                for (float v : { engine.x(), engine.y(), engine.z() })
                {
                    if (! std::isfinite (v))
                        finite = false;
                    worst = juce::jmax (worst, (double) std::abs (v));
                    if (std::abs (v) > 1.001f)
                        bounded = false;
                }
            }
        }
    }

    check (finite, "all chaos systems stay finite");
    check (bounded, "chaos outputs are normalised to -1..1", worst);
}

//==============================================================================
static Snapshot makeSnapshot()
{
    Snapshot s;
    s.g.mode = 1;
    s.g.mix = 1.0f;
    s.g.outputDb = 0.0f;
    s.g.width = 1.0f;
    s.g.oversample = 1;
    s.g.limiter = false;
    s.g.autoGain = false;
    s.g.xLow = 250.0f;
    s.g.xHigh = 3200.0f;

    s.chaos.system = chLorenz;
    s.chaos.rate = 0.4f;
    s.chaos.depthX = 0.0f;
    s.chaos.depthY = 0.0f;
    s.chaos.inject = 0.0f;

    for (auto& b : s.bands)
    {
        b.enabled = true;
        b.solo = false;
        b.x2 = false;
        b.circuit = cTriode;
        b.driveDb = 12.0f;
        b.bias = 0.0f;
        b.morph = 0.4f;
        b.feedback = 0.0f;
        b.toneHz = 12000.0f;
        b.punch = 0.0f;
        b.body = 0.0f;
        b.speed = 0.3f;
        b.character = 0.5f;
        b.mix = 1.0f;
        b.outputDb = 0.0f;
        b.chaos = 0.5f;
    }

    return s;
}

static void testNullPath()
{
    ContortEngine engine (0); // 1x: latency-free band path
    engine.prepare (48000.0, 512, 2);

    auto s = makeSnapshot();
    s.g.mode = 0;
    s.g.limiter = false;
    s.bands[0].mix = 0.0f;
    s.bands[0].driveDb = 0.0f;
    s.bands[0].punch = 0.0f;
    s.bands[0].body = 0.0f;
    s.bands[0].feedback = 0.0f;

    juce::AudioBuffer<float> buffer (2, 512);
    juce::Random random (42);
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < 512; ++i)
            buffer.setSample (ch, i, random.nextFloat() * 1.6f - 0.8f);

    auto reference = buffer;

    // Prime the oversampling filters so the comparison is steady-state.
    for (int i = 0; i < 12; ++i)
        engine.process (buffer, s);

    buffer.makeCopyOf (reference);
    engine.process (buffer, s);

    double error = 0.0;
    double energy = 0.0;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < 512; ++i)
        {
            error += std::abs (buffer.getSample (ch, i) - reference.getSample (ch, i));
            energy += std::abs (reference.getSample (ch, i));
        }

    const double relative = energy > 0.0 ? error / energy : 0.0;
    check (relative < 0.05, "mix=0 is a transparent path (oversampled)", relative);

    // Silence in must give silence out. Reset state first so filter tails from
    // the noise test above are not mistaken for a signal.
    engine.reset();
    buffer.clear();
    s.g.limiter = true;
    for (int i = 0; i < 8; ++i)
        engine.process (buffer, s);

    bool silent = true;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < 512; ++i)
            silent = silent && std::abs (buffer.getSample (ch, i)) < 1.0e-6f;

    check (silent, "silence stays silent");
}

//==============================================================================
static void testStability()
{
    bool finite = true;
    bool bounded = true;
    double worst = 0.0;
    const char* bad = "";

    for (int c = 0; c < kNumCircuits; ++c)
    {
        ContortEngine engine (3); // 8x
        engine.prepare (48000.0, 256, 2);

        auto s = makeSnapshot();
        s.g.mode = 1;
        s.g.limiter = true;
        s.g.autoGain = true;
        s.chaos.system = chChua;
        s.chaos.rate = 12.0f;
        s.chaos.depthX = 1.0f;
        s.chaos.destX = dDrive;
        s.chaos.depthY = 1.0f;
        s.chaos.destY = dFeedback;
        s.chaos.inject = 1.0f;

        for (int b = 0; b < kNumBands; ++b)
        {
            auto& band = s.bands[(size_t) b];
            band.circuit = c;
            band.driveDb = 40.0f;
            band.bias = (b % 2 == 0 ? 0.9f : -0.9f);
            band.morph = 1.0f;
            band.feedback = 1.0f;
            band.toneHz = 18000.0f;
            band.punch = 1.0f;
            band.body = 1.0f;
            band.character = 0.5f;
            band.chaos = 1.0f;
            band.x2 = true;
        }

        juce::AudioBuffer<float> buffer (2, 256);
        juce::Random random (7 + c);

        for (int block = 0; block < 120; ++block)
        {
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 256; ++i)
                    buffer.setSample (ch, i, (random.nextFloat() * 2.0f - 1.0f) * 0.9f);

            engine.process (buffer, s);

            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 256; ++i)
                {
                    const float v = buffer.getSample (ch, i);
                    if (! std::isfinite (v))
                        finite = false;
                    worst = juce::jmax (worst, (double) std::abs (v));
                    if (std::abs (v) > 1.2f)
                        bounded = false;
                }
        }

        if (! finite || ! bounded)
            bad = circuitName (c).toRawUTF8();
    }

    check (finite, "extreme settings never produce NaN or infinity");
    check (bounded, "limiter holds the output at full scale", worst);
    if (! finite || ! bounded)
        std::printf ("       offending circuit: %s\n", bad);
}

//==============================================================================
static void testChaosDeterminism()
{
    auto render = [] (std::vector<float>& out)
    {
        ChaosEngine engine;
        engine.prepare (48000.0);
        engine.setSystem (chRossler);
        engine.setRate (2.0f);

        out.clear();
        for (int i = 0; i < 2000; ++i)
        {
            engine.advance (32.0f / 48000.0f);
            out.push_back (engine.x());
        }
    };

    std::vector<float> a, b;
    render (a);
    render (b);

    bool identical = a.size() == b.size();
    for (size_t i = 0; identical && i < a.size(); ++i)
        identical = a[i] == b[i];

    check (identical, "chaos rendering is deterministic");
}

//==============================================================================
static void testBandReconstruction()
{
    ContortEngine engine (0); // 1x
    engine.prepare (48000.0, 512, 2);

    auto s = makeSnapshot();
    s.g.mode = 1;
    s.g.limiter = false;
    s.g.autoGain = false;
    s.g.mix = 1.0f;

    for (auto& b : s.bands)
    {
        b.driveDb = 0.0f;
        b.bias = 0.0f;
        b.feedback = 0.0f;
        b.punch = 0.0f;
        b.body = 0.0f;
        b.mix = 0.0f;
        b.outputDb = 0.0f;
        b.toneHz = 18000.0f;
    }

    juce::AudioBuffer<float> buffer (2, 512);
    juce::Random random (99);
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < 512; ++i)
            buffer.setSample (ch, i, random.nextFloat() * 1.2f - 0.6f);

    auto reference = buffer;

    for (int i = 0; i < 24; ++i)
    {
        buffer.makeCopyOf (reference);
        engine.process (buffer, s);
    }

    buffer.makeCopyOf (reference);
    engine.process (buffer, s);

    double error = 0.0, energy = 0.0;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < 512; ++i)
        {
            error += std::abs (buffer.getSample (ch, i) - reference.getSample (ch, i));
            energy += std::abs (reference.getSample (ch, i));
        }

    check (energy > 0.0 && error / energy < 1.0e-4, "three bands reconstruct the input exactly",
           energy > 0.0 ? error / energy : 0.0);
}

//==============================================================================
static void testCircuitOutput()
{
    bool finite = true;
    double smallest = 1.0e9;
    const char* quietest = "";

    for (int c = 0; c < kNumCircuits; ++c)
    {
        ContortEngine engine (1); // 2x
        engine.prepare (48000.0, 512, 2);

        auto s = makeSnapshot();
        s.g.mode = 0;
        s.g.limiter = false;
        s.g.autoGain = false;
        s.chaos.depthX = 0.0f;
        s.chaos.depthY = 0.0f;

        s.bands[0].circuit = c;
        s.bands[0].driveDb = 12.0f;
        s.bands[0].mix = 1.0f;
        s.bands[0].toneHz = 18000.0f;
        s.bands[0].punch = 0.0f;
        s.bands[0].body = 0.0f;
        s.bands[0].feedback = 0.0f;
        s.bands[0].chaos = 0.0f;

        juce::AudioBuffer<float> buffer (2, 512);
        double phase = 0.0;
        double rms = 0.0;

        for (int block = 0; block < 24; ++block)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float v = 0.40f * (float) std::sin (phase);
                phase += 2.0 * juce::MathConstants<double>::pi * 220.0 / 48000.0;
                buffer.setSample (0, i, v);
                buffer.setSample (1, i, v);
            }

            engine.process (buffer, s);

            if (block == 23)
            {
                double sum = 0.0;
                for (int i = 0; i < 512; ++i)
                {
                    const float v = buffer.getSample (0, i);
                    finite = finite && std::isfinite (v);
                    sum += (double) v * v;
                }
                rms = std::sqrt (sum / 512.0);
            }
        }

        if (rms < smallest)
        {
            smallest = rms;
            quietest = circuitName (c).toRawUTF8();
        }
    }

    check (finite, "every circuit renders a finite sine");
    check (smallest > 0.02, "no circuit collapses to silence", smallest);
    if (smallest <= 0.02)
        std::printf ("       quietest circuit: %s\n", quietest);
}

//==============================================================================
static void testOversamplingPath()
{
    ContortEngine engine (2); // 4x
    engine.prepare (48000.0, 512, 2);

    auto s = makeSnapshot();
    s.g.mode = 0;
    s.g.limiter = false;
    s.g.autoGain = false;

    s.bands[0].mix = 0.0f;
    s.bands[0].driveDb = 0.0f;
    s.bands[0].punch = 0.0f;
    s.bands[0].body = 0.0f;
    s.bands[0].feedback = 0.0f;

    juce::AudioBuffer<float> buffer (2, 512);
    double phase = 0.0;
    double inRms = 0.0, outRms = 0.0;

    for (int block = 0; block < 40; ++block)
    {
        for (int i = 0; i < 512; ++i)
        {
            const float v = 0.35f * (float) std::sin (phase);
            phase += 2.0 * juce::MathConstants<double>::pi * 440.0 / 48000.0;
            buffer.setSample (0, i, v);
            buffer.setSample (1, i, v);
        }

        double si = 0.0;
        for (int i = 0; i < 512; ++i)
            si += (double) buffer.getSample (0, i) * (double) buffer.getSample (0, i);

        engine.process (buffer, s);

        if (block >= 36)
        {
            double so = 0.0;
            for (int i = 0; i < 512; ++i)
                so += (double) buffer.getSample (0, i) * (double) buffer.getSample (0, i);

            inRms += std::sqrt (si / 512.0);
            outRms += std::sqrt (so / 512.0);
        }
    }

    const double ratio = inRms > 0.0 ? outRms / inRms : 0.0;
    check (ratio > 0.9 && ratio < 1.1, "oversampled dry path preserves level", ratio);
}

//==============================================================================
static void testChaosRouting()
{
    auto render = [] (float depth, std::vector<float>& out)
    {
        ContortEngine engine (0);
        engine.prepare (48000.0, 512, 2);

        auto s = makeSnapshot();
        s.g.mode = 0;
        s.g.limiter = false;
        s.chaos.system = chLorenz;
        s.chaos.rate = 3.0f;
        s.chaos.depthX = depth;
        s.chaos.destX = dDrive;
        s.chaos.depthY = 0.0f;
        s.bands[0].chaos = 1.0f;
        s.bands[0].punch = 0.0f;
        s.bands[0].body = 0.0f;

        juce::AudioBuffer<float> buffer (2, 512);
        out.clear();

        for (int block = 0; block < 60; ++block)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float v = 0.3f * std::sin ((float) (block * 512 + i) * 0.05f);
                buffer.setSample (0, i, v);
                buffer.setSample (1, i, v);
            }

            engine.process (buffer, s);

            if (block >= 30)
                for (int i = 0; i < 512; ++i)
                    out.push_back (buffer.getSample (0, i));
        }
    };

    std::vector<float> dry, chaotic;
    render (0.0f, dry);
    render (1.0f, chaotic);

    double diff = 0.0, energy = 0.0;
    for (size_t i = 0; i < dry.size(); ++i)
    {
        diff += std::abs (dry[i] - chaotic[i]);
        energy += std::abs (dry[i]);
    }

    check (! dry.empty() && diff / juce::jmax (1.0e-9, energy) > 0.02,
           "chaos routing changes the audio output", energy > 0.0 ? diff / energy : 0.0);
}

//==============================================================================
int main()
{
    std::printf ("ACNA CONTORT - DSP test suite\n");
    std::printf ("-----------------------------\n");

    testTransferCurves();
    testAntiderivativeConsistency();
    testChaosBounded();
    testChaosDeterminism();
    testNullPath();
    testBandReconstruction();
    testCircuitOutput();
    testOversamplingPath();
    testChaosRouting();
    testStability();

    std::printf ("-----------------------------\n");
    if (failures == 0)
        std::printf ("ALL TESTS PASSED\n");
    else
        std::printf ("%d FAILURE(S)\n", failures);

    return failures == 0 ? 0 : 1;
}
