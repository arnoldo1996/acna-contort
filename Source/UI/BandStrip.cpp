#include "UI/BandStrip.h"
#include "Plugin/PluginProcessor.h"

namespace contort
{

BandStrip::BandStrip (ContortProcessor& p, int bandIndex)
    : proc (p),
      index (bandIndex),
      circuit (p.apvts, bandId (bandIndex, "circuit")),
      enable (p.apvts, bandId (bandIndex, "on"), "Band enabled"),
      solo (p.apvts, bandId (bandIndex, "solo"), "S"),
      x2 (p.apvts, bandId (bandIndex, "x2"), "X2")
{
    addAndMakeVisible (circuit);
    addAndMakeVisible (enable);
    addAndMakeVisible (solo);
    addAndMakeVisible (x2);

    static const char* ids[] = { "drive", "bias", "morph", "feedback", "tone",
                                 "punch", "body", "speed", "mix", "output" };
    static const char* names[] = { "Drive", "Bias", "Morph", "Feedback", "Tone",
                                   "Punch", "Body", "Speed", "Mix", "Output" };

    for (int i = 0; i < 10; ++i)
    {
        knobs[(size_t) i] = std::make_unique<Knob> (p.apvts, bandId (bandIndex, ids[i]), names[i]);
        addAndMakeVisible (*knobs[(size_t) i]);
    }

    knobs[1]->setBipolar (true);

    characterBar = std::make_unique<ParamBar> (p.apvts, bandId (bandIndex, "character"), "Character");
    chaosBar = std::make_unique<ParamBar> (p.apvts, bandId (bandIndex, "chaos"), "Chaos Depth");
    addAndMakeVisible (*characterBar);
    addAndMakeVisible (*chaosBar);

    x2.setTooltip ("Second drive stage after the tone filter");
    solo.setTooltip ("Solo this band");
}

void BandStrip::setSelected (bool shouldBeSelected)
{
    selected = shouldBeSelected;
    repaint();
}

void BandStrip::setSingleMode (bool isSingle)
{
    singleMode = isSingle;

    const bool audible = ! singleMode || index == 0;
    setAlpha (audible ? 1.0f : 0.36f);
    setEnabled (audible);
    repaint();
}

void BandStrip::mouseDown (const juce::MouseEvent&)
{
    if (onSelected)
        onSelected (index);
}

void BandStrip::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    theme::drawPanel (g, b, {}, {}, selected);

    if (selected)
    {
        g.setColour (theme::accent);
        g.fillRect (b.getX(), b.getY() + 12.0f, 2.0f, b.getHeight() - 24.0f);
    }

    static const char* roles[] = { "LOW", "MID", "HIGH" };
    const juce::String role = singleMode && index == 0 ? "FULL BAND" : juce::String (roles[index]) + " BAND";

    auto titleArea = headerBounds.withTrimmedLeft (24).withTrimmedRight (66);

    g.setColour (isEnabled() ? theme::text : theme::textOff);
    g.setFont (theme::titleFont (11.0f));
    g.drawText (role, titleArea, juce::Justification::centredLeft, false);

    g.setColour (theme::textOff);
    g.setFont (theme::mono (8.0f));
    g.drawText ("BAND " + juce::String (index + 1), titleArea,
                juce::Justification::centredRight, false);

    g.setColour (theme::textOff);
    g.setFont (theme::titleFont (7.0f));
    g.drawText ("CIRCUIT", circuitLabelBounds, juce::Justification::centredLeft, false);

    // band identity stripe
    const auto stripeColour = index == 0 ? theme::chaos : (index == 1 ? theme::accent : theme::cool);
    g.setColour (stripeColour.withAlpha (0.55f));
    g.fillRect (juce::Rectangle<float> (b.getX() + 1.0f, b.getY() + 30.0f, 2.0f, 14.0f));
}

void BandStrip::resized()
{
    auto r = getLocalBounds().reduced (12, 10);

    headerBounds = r.removeFromTop (22);
    auto header = headerBounds;

    auto led = header.removeFromLeft (18);
    enable.setBounds (led.withSizeKeepingCentre (14, 14));
    header.removeFromLeft (2);

    auto chips = header.removeFromRight (62);
    x2.setBounds (chips.removeFromRight (30).reduced (0, 2));
    chips.removeFromRight (4);
    solo.setBounds (chips.removeFromRight (26).reduced (0, 2));

    auto circuitRow = r.removeFromTop (28);
    circuitLabelBounds = circuitRow.removeFromLeft (52);
    circuitBounds = circuitRow;
    circuit.setBounds (circuitRow.withTrimmedBottom (2));

    r.removeFromTop (6);

    auto bars = r.removeFromBottom (40);
    characterBar->setBounds (bars.removeFromTop (19));
    bars.removeFromTop (2);
    chaosBar->setBounds (bars.removeFromTop (19));

    const int columns = 5;
    const int rows = 2;
    const int cw = r.getWidth() / columns;
    const int chh = r.getHeight() / rows;

    for (int i = 0; i < 10; ++i)
    {
        const int col = i % columns;
        const int row = i / columns;
        auto cell = juce::Rectangle<int> (r.getX() + col * cw, r.getY() + row * chh, cw, chh);
        knobs[(size_t) i]->setBounds (cell.reduced (2));
    }
}

} // namespace contort
