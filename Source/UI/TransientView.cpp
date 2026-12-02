#include "UI/TransientView.h"
#include "UI/Theme.h"
#include "Plugin/PluginProcessor.h"

namespace contort
{

TransientView::TransientView (ContortProcessor& p) : proc (p) {}

void TransientView::refresh()
{
    history[(size_t) pos] = proc.transient.load();
    pos = (pos + 1) % kHistory;
    repaint();
}

void TransientView::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    theme::drawPanel (g, bounds, "SCULPT", "TRANSIENT FOLLOWER", true);

    auto content = bounds.reduced (12.0f);
    content.removeFromTop (24.0f);

    // ---- transient history ------------------------------------------------
    auto graph = content.removeFromTop (content.getHeight() * 0.44f);
    theme::drawPlate (g, graph, theme::inset, theme::line, 5.0f);
    theme::drawGrid (g, graph.reduced (5.0f), 8, 4, theme::line, 0.7f);

    auto gi = graph.reduced (6.0f);

    juce::Path fill, line;

    for (int i = 0; i < kHistory; ++i)
    {
        const int idx = (pos + i) % kHistory;
        const float v = juce::jlimit (0.0f, 1.0f, history[(size_t) idx]);
        const float x = gi.getX() + gi.getWidth() * (float) i / (float) (kHistory - 1);
        const float y = gi.getBottom() - v * gi.getHeight();

        if (i == 0)
        {
            fill.startNewSubPath (x, gi.getBottom());
            fill.lineTo (x, y);
            line.startNewSubPath (x, y);
        }
        else
        {
            fill.lineTo (x, y);
            line.lineTo (x, y);
        }
    }

    fill.lineTo (gi.getRight(), gi.getBottom());
    fill.closeSubPath();

    g.setColour (theme::chaos.withAlpha (0.18f));
    g.fillPath (fill);
    g.setColour (theme::chaos.withAlpha (0.85f));
    g.strokePath (line, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));

    g.setColour (theme::textOff);
    g.setFont (theme::mono (8.0f));
    g.drawText ("ATTACK", gi.withHeight (10).toNearestInt(), juce::Justification::topLeft, false);

    const float transient = proc.transient.load();
    g.setColour (theme::accent);
    g.setFont (theme::titleFont (16.0f));
    auto valueArea = gi.removeFromRight (52).withHeight (22).toNearestInt();
    g.drawText (juce::String (juce::roundToInt (transient * 100.0f)) + "%",
                valueArea, juce::Justification::topRight, false);

    content.removeFromTop (8.0f);

    // ---- band energy ------------------------------------------------------
    static const char* roles[] = { "LOW", "MID", "HIGH" };
    const juce::Colour bandColours[] { theme::chaos, theme::accent, theme::cool };

    for (int b = 0; b < kNumBands; ++b)
    {
        auto row = content.removeFromTop (18);
        content.removeFromTop (3);

        auto label = row.removeFromLeft (34);
        g.setColour (theme::textDim);
        g.setFont (theme::titleFont (7.5f));
        g.drawText (roles[b], label, juce::Justification::centredLeft, false);

        auto meter = row.reduced (0, 5);
        g.setColour (theme::inset);
        g.fillRect (meter);
        g.setColour (theme::line);
        g.drawRect (meter, 1.0f);

        const float energy = juce::jlimit (0.0f, 1.0f, std::sqrt (proc.bandEnergy[(size_t) b].load()));
        g.setColour (bandColours[b].withAlpha (0.9f));
        g.fillRect (meter.withWidth (meter.getWidth() * energy));

        g.setColour (theme::textOff);
        g.setFont (theme::mono (7.5f));
        g.drawText (juce::String (juce::roundToInt (energy * 100.0f)),
                    row, juce::Justification::centredRight, false);
    }

    content.removeFromTop (4.0f);

    // ---- input / output peaks --------------------------------------------
    auto meters = content.removeFromTop (30);

    auto drawPeak = [&] (juce::Rectangle<float> area, const juce::String& label, float value,
                         juce::Colour colour)
    {
        g.setColour (theme::textOff);
        g.setFont (theme::titleFont (7.0f));
        g.drawText (label, area.removeFromTop (9.0f), juce::Justification::centredLeft, false);

        g.setColour (theme::inset);
        g.fillRect (area.withHeight (5.0f));
        g.setColour (theme::line);
        g.drawRect (area.withHeight (5.0f), 1.0f);
        g.setColour (colour);
        g.fillRect (area.withHeight (5.0f).withWidth (
            area.getWidth() * juce::jlimit (0.0f, 1.0f, value)));
    };

    auto left = meters.removeFromLeft (meters.getWidth() / 2.0f - 4.0f);
    meters.removeFromLeft (8.0f);

    drawPeak (left, "INPUT", proc.inPeak[0].load(), theme::chaos);
    drawPeak (meters, "OUTPUT", proc.outPeak[0].load(), theme::accent);
}

} // namespace contort
