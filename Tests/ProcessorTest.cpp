#include "Plugin/PluginProcessor.h"

#include <cmath>
#include <cstdio>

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

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    std::setvbuf (stdout, nullptr, _IONBF, 0);

    std::printf ("ACNA CONTORT - processor integration test\n");
    std::printf ("-----------------------------------------\n");

    ContortProcessor proc;
    std::printf ("processor constructed\n");

    const int expectedParams = 10 + 8 + contort::kNumBands * 16;
    check (proc.getParameters().size() == expectedParams,
           "parameter count matches the layout", proc.getParameters().size());

    check (proc.getName() == "ACNA CONTORT", "product name is ACNA CONTORT");
    check (proc.getNumFactoryPatches() >= 10, "factory library is populated",
           proc.getNumFactoryPatches());

    proc.setPlayConfigDetails (2, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);

    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;

    bool finite = true;
    double peak = 0.0;

    for (int block = 0; block < 80; ++block)
    {
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 512; ++i)
                buffer.setSample (ch, i, std::sin ((float) (block * 512 + i) * 0.031f) * 0.6f);

        proc.processBlock (buffer, midi);

        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 512; ++i)
            {
                const float v = buffer.getSample (ch, i);
                finite = finite && std::isfinite (v);
                peak = juce::jmax (peak, (double) std::abs (v));
            }
    }

    check (finite, "processed output is finite");
    check (peak <= 1.0, "output limiter keeps full-scale material in range", peak);

    // ---- latency reporting ------------------------------------------------
    check (proc.getLatencySamples() >= 0, "latency is reported",
           proc.getLatencySamples());

    // ---- state round-trip -------------------------------------------------
    if (auto* p = proc.apvts.getParameter ("b2drive"))
        p->setValueNotifyingHost (p->convertTo0to1 (27.5f));

    juce::MemoryBlock state;
    proc.getStateInformation (state);
    check (state.getSize() > 0, "state serialises", (double) state.getSize());

    if (auto* p = proc.apvts.getParameter ("b2drive"))
        p->setValueNotifyingHost (p->convertTo0to1 (3.0f));

    proc.setStateInformation (state.getData(), (int) state.getSize());

    if (auto* p = proc.apvts.getParameter ("b2drive"))
        check (std::abs (p->convertFrom0to1 (p->getValue()) - 27.5f) < 0.2f,
               "state round-trip restores parameters",
               p->convertFrom0to1 (p->getValue()));

    // ---- factory presets --------------------------------------------------
    const int preset = 4;
    proc.loadFactoryPatch (preset);
    check (proc.getCurrentPatch() == preset, "factory preset loads by index");

    if (auto* p = proc.apvts.getParameter ("chSystem"))
        check ((int) std::lround (p->convertFrom0to1 (p->getValue())) == 0,
               "factory preset applies parameter values");

    // Environment choices survive factory preset changes.
    if (auto* p = proc.apvts.getParameter ("theme"))
    {
        p->setValueNotifyingHost (p->convertTo0to1 (2.0f));
        proc.loadFactoryPatch (3);
        check (std::abs (p->convertFrom0to1 (p->getValue()) - 2.0f) < 0.01f,
               "theme is preserved across factory presets",
               p->convertFrom0to1 (p->getValue()));
    }

    // ---- user preset round-trip ------------------------------------------
    const juce::String testName = "ACNA CONTORT TEST";
    const bool saved = proc.presets.saveCurrent (testName, "User");
    check (saved, "user preset saves to Documents/ACNA Audio/CONTORT/Presets");

    int found = -1;
    for (int i = 0; i < (int) proc.presets.getEntries().size(); ++i)
        if (proc.presets.getEntries()[(size_t) i].name == testName)
            found = i;

    check (found >= 0, "saved preset appears in the library", found);

    if (saved && found >= 0)
    {
        proc.presets.loadIndex (found);
        check (proc.presets.currentName() == testName, "user preset loads by index");
        check (proc.presets.deleteIndex (found), "user preset deletes cleanly");
    }

    // ---- mono handling ----------------------------------------------------
    juce::AudioBuffer<float> mono (1, 256);
    for (int i = 0; i < 256; ++i)
        mono.setSample (0, i, std::sin ((float) i * 0.05f) * 0.4f);

    juce::AudioBuffer<float> monoOut (1, 256);
    monoOut.makeCopyOf (mono);
    proc.processBlock (monoOut, midi);

    bool monoFinite = true;
    for (int i = 0; i < 256; ++i)
        monoFinite = monoFinite && std::isfinite (monoOut.getSample (0, i));

    check (monoFinite, "mono buffers process cleanly");

    std::printf ("-----------------------------------------\n");
    if (failures == 0)
        std::printf ("ALL PROCESSOR TESTS PASSED\n");
    else
        std::printf ("%d FAILURE(S)\n", failures);

    return failures == 0 ? 0 : 1;
}
