#include "UI/ChaosView.h"
#include "UI/Theme.h"
#include "Plugin/PluginProcessor.h"

namespace contort
{

ChaosView::ChaosView (ContortProcessor& p) : proc (p)
{
    engine.prepare (48000.0);
}

juce::Point<float> ChaosView::project() const
{
    return { engine.x(), engine.y() };
}

void ChaosView::pushPoint (juce::Point<float> p)
{
    trail[(size_t) trailPos] = p;
    trailPos = (trailPos + 1) % kTrail;
    trailCount = juce::jmin (kTrail, trailCount + 1);
}

void ChaosView::refresh()
{
    const auto s = proc.getSnapshot();

    if (s.chaos.system != activeSystem)
    {
        activeSystem = s.chaos.system;
        engine.setSystem (activeSystem);
        engine.setRate (s.chaos.rate);
        trailPos = 0;
        trailCount = 0;
        viewReady = false;

        // Pre-roll so the display opens on a developed attractor rather than a
        // few seconds of initial transient. Pre-roll at a fixed rate so slow
        // settings still build a full trail.
        engine.setRate (1.0f);
        for (int i = 0; i < 2600; ++i)
        {
            engine.advance (1.0f / 60.0f);
            pushPoint (project());
        }
    }

    engine.setRate (s.chaos.rate);
    engine.advance (1.0f / 30.0f);
    pushPoint (project());

    ++frame;
    repaint();
}

void ChaosView::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    const auto s = proc.getSnapshot();

    theme::drawPanel (g, bounds, "ATTRACTOR",
                      chaosName (s.chaos.system).toUpperCase() + "  /  "
                          + juce::String (s.chaos.rate, s.chaos.rate < 1.0f ? 2 : 1) + " Hz",
                      true);

    auto content = bounds.reduced (12.0f);
    content.removeFromTop (24.0f);

    auto plot = content.removeFromTop (content.getHeight() - 42.0f);
    auto info = content;

    theme::drawPlate (g, plot, theme::inset, theme::line, 5.0f);
    theme::drawGrid (g, plot.reduced (5.0f), 8, 6, theme::line, 0.7f);

    const auto inside = plot.reduced (10.0f);
    const auto centre = inside.getCentre();

    // Fit the attractor to the panel while preserving aspect ratio.
    if (trailCount > 2)
    {
        float minX = 1.0e9f, maxX = -1.0e9f, minY = 1.0e9f, maxY = -1.0e9f;

        for (int i = 0; i < trailCount; ++i)
        {
            const auto p = trail[(size_t) i];
            minX = juce::jmin (minX, p.x);
            maxX = juce::jmax (maxX, p.x);
            minY = juce::jmin (minY, p.y);
            maxY = juce::jmax (maxY, p.y);
        }

        const float cx = 0.5f * (minX + maxX);
        const float cy = 0.5f * (minY + maxY);
        const float halfX = (maxX - minX) * 0.56f + 0.01f;
        const float halfY = (maxY - minY) * 0.56f + 0.01f;

        if (! viewReady)
        {
            viewCX = cx;
            viewCY = cy;
            viewHalfX = halfX;
            viewHalfY = halfY;
            viewReady = true;
        }
        else
        {
            viewCX += 0.12f * (cx - viewCX);
            viewCY += 0.12f * (cy - viewCY);
            viewHalfX += 0.12f * (halfX - viewHalfX);
            viewHalfY += 0.12f * (halfY - viewHalfY);
        }

        viewHalfX = juce::jlimit (0.02f, 4.0f, viewHalfX);
        viewHalfY = juce::jlimit (0.02f, 4.0f, viewHalfY);
    }

    const float scaleX = inside.getWidth() * 0.44f / juce::jmax (0.02f, viewHalfX);
    const float scaleY = inside.getHeight() * 0.42f / juce::jmax (0.02f, viewHalfY);

    auto toPx = [&] (juce::Point<float> p)
    {
        return juce::Point<float> (centre.x + (p.x - viewCX) * scaleX,
                                   centre.y - (p.y - viewCY) * scaleY);
    };

    g.setColour (theme::lineStrong.withAlpha (0.55f));
    g.drawVerticalLine ((int) centre.x, inside.getY(), inside.getBottom());
    g.drawHorizontalLine ((int) centre.y, inside.getX(), inside.getRight());

    const float ring = juce::jmin (inside.getWidth(), inside.getHeight()) * 0.30f;
    g.setColour (theme::chaos.withAlpha (0.26f));
    g.drawEllipse (juce::Rectangle<float> (ring * 2.0f, ring * 2.0f).withCentre (centre), 1.0f);
    g.setColour (theme::chaos.withAlpha (0.13f));
    g.drawEllipse (juce::Rectangle<float> (ring * 2.7f, ring * 2.7f).withCentre (centre), 1.0f);

    if (trailCount > 1)
    {
        const int start = (trailPos - trailCount + kTrail) % kTrail;

        for (int i = 0; i < trailCount - 1; ++i)
        {
            const int ia = (start + i) % kTrail;
            const int ib = (start + i + 1) % kTrail;
            const float age = (float) i / (float) juce::jmax (1, trailCount - 1);

            auto a = toPx (trail[(size_t) ia]);
            auto b = toPx (trail[(size_t) ib]);

            g.setColour (theme::chaos.interpolatedWith (theme::accent, age)
                             .withAlpha (0.10f + 0.65f * age));
            g.drawLine ({ a, b }, 1.1f);
        }

        const int head = (trailPos - 1 + kTrail) % kTrail;
        const auto headPx = toPx (trail[(size_t) head]);
        g.setColour (theme::accentSoft.withAlpha (0.22f));
        g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre (headPx));
        g.setColour (theme::accentSoft);
        g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre (headPx));
    }

    // ---- routing readout --------------------------------------------------
    auto row1 = info.removeFromTop (14);
    auto row2 = info.removeFromTop (14);

    g.setFont (theme::mono (8.5f));

    g.setColour (theme::chaos);
    g.drawText ("X", row1.removeFromLeft (14), juce::Justification::centredLeft, false);
    g.setColour (theme::textDim);
    g.drawText (destName (s.chaos.destX).toUpperCase() + "  "
                    + juce::String (juce::roundToInt (s.chaos.depthX * 100.0f)) + "%",
                row1, juce::Justification::centredLeft, false);

    g.setColour (theme::chaos);
    g.drawText ("Y", row2.removeFromLeft (14), juce::Justification::centredLeft, false);
    g.setColour (theme::textDim);
    g.drawText (destName (s.chaos.destY).toUpperCase() + "  "
                    + juce::String (juce::roundToInt (s.chaos.depthY * 100.0f)) + "%",
                row2, juce::Justification::centredLeft, false);

    g.setColour (theme::textOff);
    g.drawText ("SPREAD " + juce::String (juce::roundToInt (s.chaos.spread * 100.0f)) + "%"
                    + "   INJECT " + juce::String (juce::roundToInt (s.chaos.inject * 100.0f)) + "%",
                row1, juce::Justification::centredRight, false);
}

} // namespace contort
