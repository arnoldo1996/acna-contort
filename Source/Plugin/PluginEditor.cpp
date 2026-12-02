#include "Plugin/PluginEditor.h"
#include "Plugin/PluginProcessor.h"

#include <cmath>

using namespace contort;

//==============================================================================
ContortEditor::ContortEditor (ContortProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      top (p),
      scope (p),
      chaosView (p),
      transientView (p),
      spectrumView (p),
      browser (p),
      mixKnob (p.apvts, "mix", "Mix"),
      outputKnob (p.apvts, "output", "Output"),
      widthKnob (p.apvts, "width", "Width"),
      modeChoice (p.apvts, "mode"),
      oversampleChoice (p.apvts, "oversample"),
      limiterToggle (p.apvts, "limiter", "LIMITER"),
      autoGainToggle (p.apvts, "autoGain", "AUTO GAIN")
{
    setLookAndFeel (&lnf);

    addAndMakeVisible (top);

    for (int i = 0; i < kNumBands; ++i)
    {
        bands[(size_t) i] = std::make_unique<BandStrip> (p, i);
        addAndMakeVisible (*bands[(size_t) i]);
        bands[(size_t) i]->onSelected = [this] (int index) { selectBand (index); };
    }

    addAndMakeVisible (scope);
    addAndMakeVisible (chaosView);
    addAndMakeVisible (transientView);
    addAndMakeVisible (spectrumView);

    addAndMakeVisible (mixKnob);
    addAndMakeVisible (outputKnob);
    addAndMakeVisible (widthKnob);
    addAndMakeVisible (modeChoice);
    addAndMakeVisible (oversampleChoice);
    addAndMakeVisible (limiterToggle);
    addAndMakeVisible (autoGainToggle);

    addChildComponent (browser);
    browser.onClose = [this] { browser.setVisible (false); };

    top.onPrev = [this] { proc.presets.step (-1); };
    top.onNext = [this] { proc.presets.step (1); };
    top.onBrowse = [this] { browser.show(); };
    top.onSave = [this] { browser.show(); };
    top.onTheme = [this] { cycleTheme(); };

    proc.presets.onChange = [this] { updateLabels(); };

    modeChoice.setTooltip ("Single full-band chain or three independent bands");
    oversampleChoice.setTooltip ("Render quality (adds latency)");

    setSize (1200, 820);
    setResizable (true, true);
    setResizeLimits (1080, 720, 1920, 1200);

    selectBand (0);
    updateMode();
    updateLabels();
    startTimerHz (30);
}

ContortEditor::~ContortEditor()
{
    stopTimer();
    proc.presets.onChange = nullptr;
    setLookAndFeel (nullptr);
}

//==============================================================================
void ContortEditor::paint (juce::Graphics& g)
{
    g.fillAll (theme::bg);

    // faint field grid
    g.setColour (theme::line.withAlpha (0.18f));
    for (int x = 0; x < getWidth(); x += 48)
        g.drawVerticalLine (x, 0.0f, (float) getHeight());
    for (int y = 0; y < getHeight(); y += 48)
        g.drawHorizontalLine (y, 0.0f, (float) getWidth());

    // accent bloom behind the header
    juce::ColourGradient glow (theme::accent.withAlpha (0.09f),
                               (float) getWidth() * 0.5f, -40.0f,
                               juce::Colours::transparentBlack,
                               (float) getWidth() * 0.5f, 260.0f, true);
    g.setGradientFill (glow);
    g.fillRect (getLocalBounds().removeFromTop (280));

    theme::drawPanel (g, globalBounds.toFloat(), "OUTPUT", "GLOBAL", true);
}

void ContortEditor::resized()
{
    auto area = getLocalBounds().reduced (12);

    top.setBounds (area.removeFromTop (46));
    area.removeFromTop (8);

    const int gap = 8;
    const int height = area.getHeight();
    const int row1H = (int) (height * 0.36f);
    const int bandH = (int) (height * 0.37f);
    const int footH = height - row1H - bandH - 2 * gap;

    auto row1 = area.removeFromTop (row1H);
    const int w = row1.getWidth();
    const int scopeW = (int) (w * 0.30f);
    const int chaosW = (int) (w * 0.40f);

    scope.setBounds (row1.removeFromLeft (scopeW));
    row1.removeFromLeft (gap);
    chaosView.setBounds (row1.removeFromLeft (chaosW));
    row1.removeFromLeft (gap);
    transientView.setBounds (row1);

    area.removeFromTop (gap);

    auto bandRow = area.removeFromTop (bandH);
    const int bw = (bandRow.getWidth() - 2 * gap) / 3;

    for (int i = 0; i < kNumBands; ++i)
    {
        bands[(size_t) i]->setBounds (bandRow.removeFromLeft (bw));
        if (i < kNumBands - 1)
            bandRow.removeFromLeft (gap);
    }

    area.removeFromTop (gap);

    auto foot = area.removeFromTop (footH);
    const int specW = (int) (foot.getWidth() * 0.62f);
    spectrumView.setBounds (foot.removeFromLeft (specW));
    foot.removeFromLeft (gap);
    globalBounds = foot;

    auto gArea = globalBounds.reduced (14);
    gArea.removeFromTop (28);

    auto controls = gArea.removeFromTop (26);
    modeChoice.setBounds (controls.removeFromLeft (112));
    controls.removeFromLeft (6);
    oversampleChoice.setBounds (controls.removeFromLeft (76));
    controls.removeFromLeft (10);
    limiterToggle.setBounds (controls.removeFromLeft (66));
    controls.removeFromLeft (6);
    autoGainToggle.setBounds (controls.removeFromLeft (84));

    gArea.removeFromTop (6);

    auto knobRow = gArea;
    const int kw = knobRow.getWidth() / 3;
    mixKnob.setBounds (knobRow.removeFromLeft (kw).reduced (6, 0));
    outputKnob.setBounds (knobRow.removeFromLeft (kw).reduced (6, 0));
    widthKnob.setBounds (knobRow.reduced (6, 0));

    browser.setBounds (getLocalBounds());
}

//==============================================================================
void ContortEditor::showPresetBrowser()
{
    browser.show();
}

void ContortEditor::timerCallback()
{
    const int themeIndex = (int) std::lround ((*proc.ph.g[contort::gTheme]).load());

    if (themeIndex != appliedTheme)
    {
        appliedTheme = themeIndex;
        applyTheme (themeIndex);
    }

    const int mode = (int) std::lround ((*proc.ph.g[contort::gMode]).load());
    if (mode != lastMode)
        updateMode();

    scope.refresh();
    chaosView.refresh();
    transientView.refresh();
    spectrumView.refresh();

    if (proc.presets.currentName() != lastPreset)
    {
        lastPreset = proc.presets.currentName();
        updateLabels();
    }
}

void ContortEditor::applyTheme (int index)
{
    theme::setTheme (index);
    lnf.refreshColours();
    top.setThemeName (theme::themeName (index));
    sendLookAndFeelChange();
    repaint();
}

bool ContortEditor::keyPressed (const juce::KeyPress& key)
{
    if (acna::brandtheme::handleThemeKey (key))
    {
        theme::refreshBrandPalette();
        lnf.refreshColours();
        sendLookAndFeelChange();
        repaint();
        return true;
    }
    return false;
}

void ContortEditor::updateLabels()
{
    top.setPreset (proc.presets.currentName(), proc.presets.currentCategory());
    top.setThemeName (theme::themeName (appliedTheme >= 0 ? appliedTheme : 0));
    lastPreset = proc.presets.currentName();
}

void ContortEditor::updateMode()
{
    lastMode = (int) std::lround ((*proc.ph.g[contort::gMode]).load());
    const bool single = lastMode == 0;

    for (int i = 0; i < kNumBands; ++i)
        bands[(size_t) i]->setSingleMode (single);

    if (single && selectedBand != 0)
        selectBand (0);
}

void ContortEditor::selectBand (int index)
{
    selectedBand = juce::jlimit (0, kNumBands - 1, index);

    for (int i = 0; i < kNumBands; ++i)
        bands[(size_t) i]->setSelected (i == selectedBand);

    scope.setBand (selectedBand);
}

void ContortEditor::cycleTheme()
{
    const int current = (int) std::lround ((*proc.ph.g[contort::gTheme]).load());
    const int next = (current + 1) % theme::kNumThemes;

    if (auto* p = proc.apvts.getParameter ("theme"))
        p->setValueNotifyingHost (p->convertTo0to1 ((float) next));
}

