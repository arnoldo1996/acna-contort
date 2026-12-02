#include "UI/TopBar.h"
#include "Plugin/PluginProcessor.h"
#include "AcnaBrand.h"

namespace contort
{

TopBar::TopBar (ContortProcessor& p) : proc (p)
{
    addAndMakeVisible (prev);
    addAndMakeVisible (next);
    addAndMakeVisible (browse);
    addAndMakeVisible (save);
    addAndMakeVisible (themeButton);

    prev.onClick = [this] { if (onPrev) onPrev(); };
    next.onClick = [this] { if (onNext) onNext(); };
    browse.onClick = [this] { if (onBrowse) onBrowse(); };
    save.onClick = [this] { if (onSave) onSave(); };
    themeButton.onClick = [this] { if (onTheme) onTheme(); };

    themeButton.setTint (theme::chaos);
    save.setTint (theme::chaos);
    browse.setTint (theme::accent);
}

void TopBar::setPreset (const juce::String& name, const juce::String& category)
{
    presetName = name;
    presetCategory = category;
    browse.setButtonText (name.toUpperCase() + "   /   " + category.toUpperCase());
    repaint();
}

void TopBar::setThemeName (const juce::String& name)
{
    themeLabel = name.toUpperCase();
    themeButton.setButtonText ("THEME " + themeLabel);
    browse.setTint (theme::accent);
    save.setTint (theme::chaos);
    themeButton.setTint (theme::chaos);
    repaint();
}

void TopBar::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    g.setGradientFill (juce::ColourGradient (theme::panelAlt, b.getX(), b.getY(),
                                             theme::panel, b.getX(), b.getBottom(), false));
    g.fillRect (b);

    g.setColour (theme::line);
    g.fillRect (b.getX(), b.getBottom() - 1.0f, b.getWidth(), 1.0f);

    g.setColour (theme::accent);
    g.fillRect (b.getX() + 14.0f, b.getBottom() - 2.0f, 92.0f, 2.0f);

    // mark
    acna::brand::drawMark (g, juce::Rectangle<float> (16.0f, 7.0f, 20.0f, 20.0f),
                           theme::textOff, theme::accent);

    const float x = 42.0f;
    g.setFont (theme::titleFont (21.0f));
    g.setColour (theme::text);
    g.drawText ("CONTORT", juce::Rectangle<float> (x, 17.0f, 180.0f, 28.0f),
                juce::Justification::centredLeft, false);

    // accent slash between A and C? draw a thin separators after the wordmark
    g.setColour (theme::accent);
    g.fillRect (x + 132.0f, 22.0f, 3.0f, 17.0f);

    g.setFont (theme::titleFont (8.0f));
    g.setColour (theme::textDim);
    g.drawText ("CHAOS DISTORTION PROCESSOR",
                juce::Rectangle<float> (x + 142.0f, 24.0f, 220.0f, 14.0f),
                juce::Justification::centredLeft, false);

    g.setColour (theme::chaos.withAlpha (0.8f));
    g.fillEllipse (x + 142.0f, 40.0f, 3.0f, 3.0f);
}

void TopBar::resized()
{
    auto r = getLocalBounds().reduced (12, 10);

    auto right = r.removeFromRight (300);
    themeButton.setBounds (right.removeFromRight (128));
    right.removeFromRight (8);
    save.setBounds (right.removeFromRight (56));

    auto centre = r.removeFromRight (juce::jmin (430, r.getWidth() - 330));
    centre = centre.withSizeKeepingCentre (juce::jmin (430, centre.getWidth()),
                                           juce::jmin (30, centre.getHeight()));

    prev.setBounds (centre.removeFromLeft (28).reduced (0, 2));
    centre.removeFromLeft (4);
    next.setBounds (centre.removeFromRight (28).reduced (0, 2));
    centre.removeFromRight (4);
    browse.setBounds (centre.reduced (0, 2));
}

} // namespace contort
