#include "Plugin/PluginProcessor.h"
#include "Plugin/PluginEditor.h"

#include <juce_gui_extra/juce_gui_extra.h>

#include <cmath>
#include <iostream>

/**
    Renders the editor off-screen so the interface can be reviewed without a DAW.
    Usage: CONTORT_UI_PREVIEW [outputDirectory]
*/
int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;

    ContortProcessor processor;
    processor.setPlayConfigDetails (2, 2, 48000.0, 512);
    processor.prepareToPlay (48000.0, 512);

    // Drive a musical signal through the processor so spectra, meters and the
    // scope contain real data rather than idle noise.
    juce::AudioBuffer<float> block (2, 512);
    juce::MidiBuffer midi;
    juce::Random random (0x5eed);
    double phase[6] {};

    auto renderSeconds = [&] (double seconds)
    {
        const int blocks = (int) (seconds * 48000.0 / 512.0);

        for (int b = 0; b < blocks; ++b)
        {
            for (int i = 0; i < 512; ++i)
            {
                const double t = (double) (b * 512 + i) / 48000.0;
                double l = 0.0, r = 0.0;

                const double root = 110.0 * (1.0 + 0.12 * std::sin (t * 0.7));

                for (int v = 0; v < 4; ++v)
                {
                    const double f = root * (1.0 + (double) v);
                    phase[v] += juce::MathConstants<double>::twoPi * f / 48000.0;
                    l += 0.14 / (1.0 + v) * std::sin (phase[v]);
                    r += 0.14 / (1.0 + v) * std::sin (phase[v] + 0.3 * v);
                }

                const auto hit = std::exp (-std::fmod (t, 0.5) * 9.0) * 0.55;
                l += hit * (random.nextFloat() * 2.0f - 1.0f);
                r += hit * (random.nextFloat() * 2.0f - 1.0f);

                block.setSample (0, i, (float) l * 0.7f);
                block.setSample (1, i, (float) r * 0.7f);
            }

            processor.processBlock (block, midi);
        }
    };

    processor.loadFactoryPatch (3); // Chua Choir
    renderSeconds (6.0);

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());

    if (editor == nullptr)
    {
        std::cerr << "Failed to create editor\n";
        return 1;
    }

    editor->setSize (1200, 820);
    editor->setVisible (true);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (300);

    const juce::File outputDirectory = argc > 1
                                           ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])
                                           : juce::File::getCurrentWorkingDirectory().getChildFile ("docs/images");
    outputDirectory.createDirectory();

    auto writeSnapshot = [&] (const juce::String& name)
    {
        juce::MessageManager::getInstance()->runDispatchLoopUntil (220);

        auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
        auto file = outputDirectory.getChildFile ("contort_" + name + ".png");
        file.deleteFile();

        auto stream = std::unique_ptr<juce::FileOutputStream> (file.createOutputStream());
        if (stream == nullptr)
        {
            std::cerr << "Cannot write " << file.getFullPathName() << '\n';
            return false;
        }

        juce::PNGImageFormat png;
        if (! png.writeImageToStream (image, *stream))
        {
            std::cerr << "PNG encode failed\n";
            return false;
        }

        std::cout << "Wrote " << file.getFullPathName() << "\n";
        return true;
    };

    if (! writeSnapshot ("main"))
        return 1;

    static const char* themes[] { "molten", "volt", "vapour", "ember" };

    for (int t = 0; t < 4; ++t)
    {
        if (auto* p = processor.apvts.getParameter ("theme"))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) t));

        renderSeconds (0.4);

        if (! writeSnapshot (themes[t]))
            return 1;
    }

    // A single-band view.
    processor.loadFactoryPatch (9); // Melted Valve

    if (auto* p = processor.apvts.getParameter ("mode"))
        p->setValueNotifyingHost (p->convertTo0to1 (0.0f));

    renderSeconds (2.0);

    if (! writeSnapshot ("single"))
        return 1;

    editor->setSize (1080, 720);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (250);
    if (! writeSnapshot ("compact"))
        return 1;

    editor->setSize (1200, 820);

    if (auto* e = dynamic_cast<ContortEditor*> (editor.get()))
        e->showPresetBrowser();

    if (! writeSnapshot ("browser"))
        return 1;

    return 0;
}
