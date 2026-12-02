#include "Plugin/PluginProcessor.h"
#include "Plugin/PluginEditor.h"

#include <cmath>

using namespace contort;

//==============================================================================
namespace
{

struct PV
{
    const char* id;
    float value;
};

struct FactoryPatch
{
    const char* name;
    const char* category;
    std::vector<PV> values;
};

const std::vector<FactoryPatch>& factoryPatches()
{
    static const std::vector<FactoryPatch> patches
    {
        { "Init", "Foundation", {} },

        { "Basalt", "Foundation", {
            { "b1drive", 16.0f }, { "b1punch", 55.0f }, { "b1body", 45.0f }, { "b1tone", 3200.0f },
            { "b2circuit", 3.0f }, { "b2drive", 18.0f }, { "b2morph", 60.0f }, { "b2punch", 70.0f },
            { "b3circuit", 6.0f }, { "b3drive", 12.0f }, { "b3punch", 60.0f },
            { "chDepthX", 25.0f }, { "chDestX", 1.0f }, { "chRate", 0.25f }
        } },

        { "Iron Filament", "Destruction", {
            { "b1drive", 24.0f }, { "b1feedback", 42.0f }, { "b1x2", 1.0f },
            { "b2drive", 28.0f }, { "b2feedback", 55.0f }, { "b2x2", 1.0f },
            { "b3drive", 20.0f }, { "b3feedback", 30.0f },
            { "mix", 85.0f }, { "width", 140.0f }, { "xLow", 180.0f }, { "xHigh", 4200.0f },
            { "chInject", 20.0f }, { "chDepthX", 30.0f }, { "chDestX", 1.0f }
        } },

        { "Chua Choir", "Chaos", {
            { "chSystem", 2.0f }, { "chRate", 0.55f }, { "chDepthX", 65.0f }, { "chDestX", 3.0f },
            { "chDepthY", 40.0f }, { "chDestY", 2.0f }, { "chSpread", 60.0f },
            { "b1circuit", 14.0f }, { "b1drive", 14.0f }, { "b1chaos", 80.0f },
            { "b2circuit", 14.0f }, { "b2drive", 16.0f }, { "b2chaos", 80.0f },
            { "b3circuit", 14.0f }, { "b3drive", 12.0f }, { "b3chaos", 70.0f },
            { "mix", 88.0f }, { "width", 130.0f }
        } },

        { "Slow Collapse", "Chaos", {
            { "chSystem", 0.0f }, { "chRate", 0.06f }, { "chDepthX", 100.0f }, { "chDestX", 0.0f },
            { "chDepthY", 60.0f }, { "chDestY", 1.0f }, { "chInject", 15.0f },
            { "b1punch", 80.0f }, { "b2drive", 24.0f }, { "b2punch", 85.0f },
            { "b3drive", 18.0f }, { "mix", 70.0f }, { "width", 160.0f }
        } },

        { "Rust Bloom", "Texture", {
            { "b1circuit", 9.0f }, { "b1drive", 10.0f }, { "b1morph", 55.0f }, { "b1mix", 70.0f },
            { "b2circuit", 10.0f }, { "b2drive", 14.0f }, { "b2mix", 55.0f },
            { "b3circuit", 11.0f }, { "b3drive", 8.0f }, { "b3morph", 60.0f },
            { "width", 135.0f }, { "chDepthX", 20.0f }, { "chDestX", 4.0f }
        } },

        { "Terminal Bloom", "Destruction", {
            { "b1circuit", 12.0f }, { "b1drive", 6.0f }, { "b1morph", 70.0f },
            { "b2circuit", 12.0f }, { "b2drive", 12.0f }, { "b2morph", 85.0f },
            { "b3circuit", 8.0f }, { "b3drive", 14.0f },
            { "mix", 80.0f }, { "output", -3.0f }, { "width", 150.0f },
            { "chInject", 35.0f }, { "chSystem", 5.0f }, { "chRate", 6.0f }
        } },

        { "Black Glass", "Texture", {
            { "b1circuit", 8.0f }, { "b1drive", 20.0f }, { "b1tone", 2200.0f },
            { "b2circuit", 8.0f }, { "b2drive", 18.0f }, { "b2tone", 3200.0f },
            { "b3circuit", 6.0f }, { "b3drive", 12.0f }, { "b3tone", 6000.0f },
            { "b1feedback", 22.0f }, { "b2feedback", 30.0f },
            { "width", 90.0f }, { "output", -1.0f }
        } },

        { "Antenna", "Chaos", {
            { "chSystem", 1.0f }, { "chRate", 8.0f }, { "chDepthX", 55.0f }, { "chDestX", 5.0f },
            { "chDepthY", 45.0f }, { "chDestY", 4.0f }, { "chInject", 55.0f }, { "chSpread", 90.0f },
            { "b1drive", 10.0f }, { "b2drive", 22.0f }, { "b3drive", 18.0f },
            { "mix", 65.0f }, { "width", 180.0f }
        } },

        { "Melted Valve", "Foundation", {
            { "b1circuit", 0.0f }, { "b1bias", 35.0f }, { "b1drive", 14.0f },
            { "b2circuit", 1.0f }, { "b2bias", -20.0f }, { "b2drive", 18.0f },
            { "b3circuit", 5.0f }, { "b3drive", 10.0f }, { "b3tone", 7000.0f },
            { "b1punch", 45.0f }, { "b2punch", 60.0f }, { "b3punch", 50.0f },
            { "b1character", 20.0f }, { "b2character", 25.0f },
            { "chDepthX", 15.0f }, { "chDestX", 1.0f }
        } },

        { "Strange Attractor", "Chaos", {
            { "chSystem", 4.0f }, { "chRate", 2.4f }, { "chDepthX", 80.0f }, { "chDestX", 1.0f },
            { "chDepthY", 70.0f }, { "chDestY", 0.0f }, { "chInject", 35.0f }, { "chSpread", 70.0f },
            { "b1circuit", 15.0f }, { "b2circuit", 13.0f }, { "b3circuit", 14.0f },
            { "b1drive", 16.0f }, { "b2drive", 20.0f }, { "b3drive", 15.0f },
            { "b1chaos", 85.0f }, { "b2chaos", 85.0f }, { "b3chaos", 85.0f },
            { "mix", 75.0f }, { "width", 145.0f }
        } },

        { "Contortion", "Destruction", {
            { "b1drive", 30.0f }, { "b1feedback", 60.0f }, { "b1x2", 1.0f }, { "b1punch", 100.0f },
            { "b2drive", 34.0f }, { "b2feedback", 65.0f }, { "b2x2", 1.0f }, { "b2punch", 100.0f },
            { "b3drive", 26.0f }, { "b3feedback", 55.0f }, { "b3x2", 1.0f }, { "b3punch", 90.0f },
            { "chSystem", 3.0f }, { "chRate", 1.2f }, { "chDepthX", 75.0f }, { "chDestX", 0.0f },
            { "chDepthY", 60.0f }, { "chDestY", 2.0f }, { "chInject", 70.0f }, { "chSpread", 100.0f },
            { "width", 180.0f }, { "output", -4.0f }
        } }
    };

    return patches;
}

//==============================================================================
void fillSnapshot (const ParamHandles& ph, Snapshot& s)
{
    auto g = [&] (int i) { return ph.g[(size_t) i]->load(); };

    s.g.mode       = (int) std::lround (g (gMode));
    s.g.mix        = g (gMix) * 0.01f;
    s.g.outputDb   = g (gOutput);
    s.g.width      = g (gWidth) * 0.01f;
    s.g.oversample = (int) std::lround (g (gOversample));
    s.g.limiter    = g (gLimiter) > 0.5f;
    s.g.autoGain   = g (gAutoGain) > 0.5f;
    s.g.xLow       = g (gXLow);
    s.g.xHigh      = g (gXHigh);

    s.chaos.system = (int) std::lround (ph.c[(size_t) chSystem]->load());
    s.chaos.rate   = ph.c[(size_t) chRate]->load();
    s.chaos.depthX = ph.c[(size_t) chDepthX]->load() * 0.01f;
    s.chaos.destX  = (int) std::lround (ph.c[(size_t) chDestX]->load());
    s.chaos.depthY = ph.c[(size_t) chDepthY]->load() * 0.01f;
    s.chaos.destY  = (int) std::lround (ph.c[(size_t) chDestY]->load());
    s.chaos.inject = ph.c[(size_t) chInject]->load() * 0.01f;
    s.chaos.spread = ph.c[(size_t) chSpread]->load() * 0.01f;

    for (int b = 0; b < kNumBands; ++b)
    {
        const auto& h = ph.b[(size_t) b];
        auto v = [&] (int i) { return h.p[(size_t) i]->load(); };

        auto& d = s.bands[(size_t) b];
        d.enabled   = v (bpOn) > 0.5f;
        d.solo      = v (bpSolo) > 0.5f;
        d.x2        = v (bpX2) > 0.5f;
        d.circuit   = (int) std::lround (v (bpCircuit));
        d.driveDb   = v (bpDrive);
        d.bias      = v (bpBias) * 0.01f;
        d.morph     = v (bpMorph) * 0.01f;
        d.feedback  = v (bpFeedback) * 0.01f;
        d.toneHz    = v (bpTone);
        d.punch     = v (bpPunch) * 0.01f;
        d.body      = v (bpBody) * 0.01f;
        d.speed     = v (bpSpeed) * 0.01f;
        d.character = v (bpCharacter) * 0.01f;
        d.mix       = v (bpMix) * 0.01f;
        d.outputDb  = v (bpOutput);
        d.chaos     = v (bpChaos) * 0.01f;
    }
}

} // namespace

//==============================================================================
ContortProcessor::ContortProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createLayout()),
      presets (*this)
{
    ph.build (apvts);

    for (auto& v : scopeIn)  v.store (0.0f);
    for (auto& v : scopeOut) v.store (0.0f);
    for (auto& v : spectrumIn)  v.store (0.0f);
    for (auto& v : spectrumOut) v.store (0.0f);
    for (auto& v : bandEnergy)  v.store (0.0f);

    inPeak[0].store (0.0f);
    inPeak[1].store (0.0f);
    outPeak[0].store (0.0f);
    outPeak[1].store (0.0f);

    for (int i = 0; i < 4; ++i)
        engines[(size_t) i] = std::make_unique<ContortEngine> (i);

    applyInitPatch();
}

//==============================================================================
bool ContortProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    const auto& in = layouts.getMainInputChannelSet();
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo()
        && in != juce::AudioChannelSet::disabled())
        return false;

    return true;
}

//==============================================================================
void ContortProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 48000.0;
    currentBlockSize = juce::jmax (64, samplesPerBlock);

    workBuffer.setSize (2, currentBlockSize, false, false, true);
    fadeBuffer.setSize (2, currentBlockSize, false, false, true);

    for (auto& e : engines)
        e->prepare (currentSampleRate, currentBlockSize, 2);

    analysisRing.setSize (2, 4096, false, false, true);
    analysisRing.clear();
    analysisWrite = 0;
    analysisCounter = 0;

    rebuildAnalysisTables();

    activeOversampling = juce::jlimit (0, 3, (int) std::lround ((*ph.g[gOversample]).load()));
    previousOversampling = -1;
    oversampleFade = 1.0f;
    setLatencySamples (engines[(size_t) activeOversampling]->getLatencySamples());

    for (auto& v : scopeIn)  v.store (0.0f);
    for (auto& v : scopeOut) v.store (0.0f);
    for (auto& v : spectrumIn)  v.store (0.0f);
    for (auto& v : spectrumOut) v.store (0.0f);
    for (auto& v : bandEnergy)  v.store (0.0f);

    inPeak[0].store (0.0f);
    inPeak[1].store (0.0f);
    outPeak[0].store (0.0f);
    outPeak[1].store (0.0f);
    transient.store (0.0f);
    chaosX.store (0.0f);
    chaosY.store (0.0f);
}

void ContortProcessor::rebuildAnalysisTables()
{
    constexpr float fLow = 30.0f, fHigh = 20000.0f;
    const int fftSize = 2048;

    for (int b = 0; b < kNumSpectrumBins; ++b)
    {
        const float t = (float) b / (float) (kNumSpectrumBins - 1);
        spectrumFreqs[(size_t) b] = fLow * std::pow (fHigh / fLow, t);

        const float tm = (float) (b - 0.5f) / (float) (kNumSpectrumBins - 1);
        const float tp = (float) (b + 0.5f) / (float) (kNumSpectrumBins - 1);
        const float fm = fLow * std::pow (fHigh / fLow, tm);
        const float fp = fLow * std::pow (fHigh / fLow, tp);

        int lo = (int) std::lround (fm * (float) fftSize / (float) currentSampleRate);
        int hi = (int) std::lround (fp * (float) fftSize / (float) currentSampleRate);
        binLo[(size_t) b] = juce::jlimit (1, fftSize / 2 - 1, lo);
        binHi[(size_t) b] = juce::jlimit (binLo[(size_t) b] + 1, fftSize / 2 - 1,
                                          juce::jmax (hi, binLo[(size_t) b] + 1));
        smoothIn[(size_t) b] = smoothOut[(size_t) b] = 0.0f;
    }

    for (int i = 0; i < 2048; ++i)
        window[(size_t) i] = 0.5f - 0.5f * std::cos (2.0f * juce::MathConstants<float>::pi
                                                    * (float) i / 2047.0f);
}

//==============================================================================
void ContortProcessor::buildSnapshot()
{
    fillSnapshot (ph, snapshot);
}

Snapshot ContortProcessor::getSnapshot() const
{
    Snapshot s;
    fillSnapshot (ph, s);
    return s;
}

//==============================================================================
void ContortProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (midi);
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    const int numIn = buffer.getNumChannels();
    const int numOut = getTotalNumOutputChannels();

    for (int ch = numOut; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, n);

    if (n <= 0 || numOut <= 0)
        return;

    // ---- input copy / metering / analysis ---------------------------------
    float peak[2] { 0.0f, 0.0f };

    for (int ch = 0; ch < 2; ++ch)
    {
        if (numIn > 0)
        {
            const int src = juce::jmin (ch, numIn - 1);
            workBuffer.copyFrom (ch, 0, buffer, src, 0, n);
        }
        else
        {
            workBuffer.clear (ch, 0, n);
        }
    }

    for (int i = 0; i < n; ++i)
    {
        peak[0] = juce::jmax (peak[0], std::abs (workBuffer.getSample (0, i)));
        peak[1] = juce::jmax (peak[1], std::abs (workBuffer.getSample (1, i)));
    }

    inPeak[0].store (juce::jmax (peak[0], inPeak[0].load() * 0.86f));
    inPeak[1].store (juce::jmax (peak[1], inPeak[1].load() * 0.86f));

    const int oldWrite = analysisWrite;
    auto writeRingChunk = [&] (int ch, const juce::AudioBuffer<float>& src, int srcCh, int pos)
    {
        const int first = juce::jmin (n, 4096 - pos);
        analysisRing.copyFrom (ch, pos, src, srcCh, 0, first);
        if (n > first)
            analysisRing.copyFrom (ch, 0, src, srcCh, first, n - first);
    };

    writeRingChunk (0, workBuffer, 0, oldWrite);

    // scope input
    {
        int sw = scopeWrite.load();
        for (int i = 0; i < n; ++i)
        {
            const int idx = (sw + i) % kScopeSize;
            scopeIn[(size_t) idx].store (workBuffer.getSample (0, i));
        }
    }

    // ---- processing -------------------------------------------------------
    buildSnapshot();

    const int requested = juce::jlimit (0, 3, snapshot.g.oversample);

    if (requested != activeOversampling)
    {
        previousOversampling = activeOversampling;
        activeOversampling = requested;
        oversampleFade = 0.0f;
        engines[(size_t) activeOversampling]->reset();
        setLatencySamples (engines[(size_t) activeOversampling]->getLatencySamples());
    }

    const bool fading = previousOversampling >= 0 && oversampleFade < 1.0f;

    if (fading)
        for (int ch = 0; ch < 2; ++ch)
            fadeBuffer.copyFrom (ch, 0, workBuffer, ch, 0, n);

    engines[(size_t) activeOversampling]->process (workBuffer, snapshot);

    if (fading)
    {
        engines[(size_t) previousOversampling]->process (fadeBuffer, snapshot);

        for (int ch = 0; ch < 2; ++ch)
        {
            auto* a = workBuffer.getWritePointer (ch);
            const auto* b = fadeBuffer.getReadPointer (ch);

            for (int i = 0; i < n; ++i)
                a[i] = oversampleFade * a[i] + (1.0f - oversampleFade) * b[i];
        }

        oversampleFade += (float) n / (float) juce::jmax (1.0, currentSampleRate * 0.045);

        if (oversampleFade >= 1.0f)
        {
            oversampleFade = 1.0f;
            previousOversampling = -1;
        }
    }

    // ---- output analysis / scope -----------------------------------------
    writeRingChunk (1, workBuffer, 1, oldWrite);
    analysisWrite = (oldWrite + n) % 4096;

    {
        int sw = scopeWrite.load();
        for (int i = 0; i < n; ++i)
        {
            const int idx = (sw + i) % kScopeSize;
            scopeOut[(size_t) idx].store (workBuffer.getSample (0, i));
        }
        scopeWrite.store ((sw + n) % kScopeSize);
    }

    analysisCounter += n;
    if (analysisCounter >= 2048)
    {
        analysisCounter %= 2048;
        analyseSpectrum();
    }

    // ---- copy to host -----------------------------------------------------
    const int outChannels = juce::jmin (numOut, buffer.getNumChannels());

    if (outChannels > 0)
    {
        buffer.copyFrom (0, 0, workBuffer, 0, 0, n);
        if (outChannels > 1)
            buffer.copyFrom (1, 0, workBuffer, 1, 0, n);
    }

    // ---- telemetry --------------------------------------------------------
    const auto& eng = *engines[(size_t) activeOversampling];
    outPeak[0].store (juce::jmax (eng.getPeak (0), outPeak[0].load() * 0.86f));
    outPeak[1].store (juce::jmax (eng.getPeak (1), outPeak[1].load() * 0.86f));

    for (int b = 0; b < kNumBands; ++b)
        bandEnergy[(size_t) b].store (eng.getBandEnergy (b));

    transient.store (eng.getTransient());
    chaosX.store (eng.getChaosX());
    chaosY.store (eng.getChaosY());

    if (getLatencySamples() != eng.getLatencySamples())
        setLatencySamples (eng.getLatencySamples());
}

//==============================================================================
void ContortProcessor::analyseSpectrum()
{
    const int start = (analysisWrite - 2048 + 4096) % 4096;

    for (int ch = 0; ch < 2; ++ch)
    {
        for (int i = 0; i < 2048; ++i)
            fftData[(size_t) i] = analysisRing.getSample (ch, (start + i) % 4096)
                                  * window[(size_t) i];

        std::fill (fftData.begin() + 2048, fftData.end(), 0.0f);
        fft.performFrequencyOnlyForwardTransform (fftData.data());

        auto& smooth = ch == 0 ? smoothIn : smoothOut;
        auto& dest = ch == 0 ? spectrumIn : spectrumOut;

        for (int b = 0; b < kNumSpectrumBins; ++b)
        {
            float mag = 0.0f;
            for (int k = binLo[(size_t) b]; k <= binHi[(size_t) b]; ++k)
                mag = juce::jmax (mag, fftData[(size_t) k]);

            const float db = juce::Decibels::gainToDecibels (mag / 1024.0f, -100.0f);
            const float v = juce::jlimit (0.0f, 1.0f, (db + 90.0f) / 90.0f);

            smooth[(size_t) b] = juce::jmax (v, smooth[(size_t) b] * 0.72f);
            dest[(size_t) b].store (smooth[(size_t) b]);
        }
    }
}

//==============================================================================
void ContortProcessor::applyInitPatch()
{
    loadFactoryPatch (0);
}

int ContortProcessor::getNumFactoryPatches() const
{
    return (int) factoryPatches().size();
}

juce::String ContortProcessor::getFactoryPatchName (int index) const
{
    const auto& p = factoryPatches();
    if (index < 0 || index >= (int) p.size())
        return "-";
    return p[(size_t) index].name;
}

juce::String ContortProcessor::getFactoryPatchCategory (int index) const
{
    const auto& p = factoryPatches();
    if (index < 0 || index >= (int) p.size())
        return "-";
    return p[(size_t) index].category;
}

void ContortProcessor::loadFactoryPatch (int index)
{
    const auto& patches = factoryPatches();
    if (index < 0 || index >= (int) patches.size())
        return;

    // The palette and render quality are user environment choices, not part of
    // a patch's sound. Keep them when switching factory presets.
    const float savedTheme = ph.g[gTheme] != nullptr ? ph.g[gTheme]->load() : 0.0f;
    const float savedOversampling = ph.g[gOversample] != nullptr ? ph.g[gOversample]->load() : 2.0f;

    const auto& all = getParameters();
    for (auto* p : all)
        p->setValueNotifyingHost (p->getDefaultValue());

    for (const auto& pv : patches[(size_t) index].values)
        if (auto* p = apvts.getParameter (pv.id))
            p->setValueNotifyingHost (p->convertTo0to1 (pv.value));

    if (auto* p = apvts.getParameter ("theme"))
        p->setValueNotifyingHost (p->convertTo0to1 (savedTheme));

    if (auto* p = apvts.getParameter ("oversample"))
        p->setValueNotifyingHost (p->convertTo0to1 (savedOversampling));

    currentPatch = index;
    presets.setCurrentIndex (index);
}

//==============================================================================
void ContortProcessor::saveStateToTree (juce::ValueTree& root)
{
    root.appendChild (apvts.copyState(), nullptr);
}

void ContortProcessor::loadStateFromTree (const juce::ValueTree& root)
{
    if (root.getType() == apvts.state.getType())
    {
        apvts.replaceState (root.createCopy());
        return;
    }

    auto params = root.getChildWithName (apvts.state.getType());
    if (params.isValid())
        apvts.replaceState (params.createCopy());
}

void ContortProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree root ("CONTORT");
    root.setProperty ("version", 1, nullptr);
    saveStateToTree (root);

    if (auto xml = root.createXml())
        copyXmlToBinary (*xml, destData);
}

void ContortProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return;

    auto tree = juce::ValueTree::fromXml (*xml);
    if (! tree.isValid())
        return;

    if (tree.getType() == apvts.state.getType())
        apvts.replaceState (tree);
    else
        loadStateFromTree (tree);
}

//==============================================================================
juce::AudioProcessorEditor* ContortProcessor::createEditor()
{
    return new ContortEditor (*this);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ContortProcessor();
}
