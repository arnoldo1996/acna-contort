#include "UI/ScopeView.h"
#include "UI/Theme.h"
#include "Plugin/PluginProcessor.h"
#include "DSP/Drive.h"

namespace contort
{

ScopeView::ScopeView (ContortProcessor& p) : proc (p) {}

void ScopeView::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    const auto snap = proc.getSnapshot();
    const auto& bandSnap = snap.bands[(size_t) band];

    static const char* roles[] = { "LOW", "MID", "HIGH" };
    const juce::String role = snap.g.mode == 0 ? "FULL" : roles[band];

    theme::drawPanel (g, bounds, "TRANSFER", circuitName (bandSnap.circuit).toUpperCase()
                                      + "  /  " + role, true);

    auto content = bounds.reduced (12.0f);
    content.removeFromTop (24.0f);

    auto transfer = content.removeFromTop (content.getHeight() * 0.63f);
    content.removeFromTop (8.0f);
    auto scope = content;

    // ---- transfer curve ---------------------------------------------------
    theme::drawPlate (g, transfer, theme::inset, theme::line, 5.0f);
    theme::drawGrid (g, transfer.reduced (6.0f), 8, 8, theme::line, 0.9f);

    const auto inside = transfer.reduced (8.0f);
    auto xToPx = [&] (float x)
    {
        return inside.getX() + (juce::jlimit (-1.0f, 1.0f, x) + 1.0f) * 0.5f * inside.getWidth();
    };
    auto yToPx = [&] (float y)
    {
        return inside.getCentreY() - juce::jlimit (-1.35f, 1.35f, y) * 0.42f * inside.getHeight();
    };

    // unity reference
    g.setColour (theme::lineStrong.withAlpha (0.75f));
    const float dash[] { 3.0f, 4.0f };
    juce::Path ref;
    ref.startNewSubPath (xToPx (-1.0f), yToPx (-1.0f));
    ref.lineTo (xToPx (1.0f), yToPx (1.0f));
    juce::Path dashed;
    juce::PathStrokeType (1.0f).createDashedStroke (dashed, ref, dash, 2);
    g.strokePath (dashed, juce::PathStrokeType (1.0f));

    // bias axis
    const float biasX = juce::jlimit (-1.0f, 1.0f, -bandSnap.bias / 3.2f);
    g.setColour (theme::chaos.withAlpha (0.5f));
    g.drawVerticalLine ((int) xToPx (biasX), inside.getY(), inside.getBottom());

    // curve
    juce::Path curve;
    juce::Path fill;
    bool first = true;

    for (int i = 0; i <= 320; ++i)
    {
        const float x = -1.0f + 2.0f * (float) i / 320.0f;
        const float in = x * 3.2f + bandSnap.bias;
        const float y = drive::shape (bandSnap.circuit, in, bandSnap.morph);
        const juce::Point<float> p (xToPx (x), yToPx (y));

        if (first)
        {
            curve.startNewSubPath (p);
            fill.startNewSubPath (p.x, yToPx (0.0f));
            fill.lineTo (p);
            first = false;
        }
        else
        {
            curve.lineTo (p);
            fill.lineTo (p);
        }
    }

    fill.lineTo (xToPx (1.0f), yToPx (0.0f));
    fill.closeSubPath();

    g.setColour (theme::accent.withAlpha (0.10f));
    g.fillPath (fill);

    g.setColour (theme::accent.withAlpha (0.20f));
    g.strokePath (curve, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    g.setColour (theme::accent);
    g.strokePath (curve, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // input peak operating point
    const float peak = juce::jmax (proc.inPeak[0].load(), proc.inPeak[1].load());
    const float driveGain = juce::Decibels::decibelsToGain (bandSnap.driveDb);
    const float opX = juce::jlimit (-1.0f, 1.0f, peak * driveGain / 3.2f);
    const float opY = drive::shape (bandSnap.circuit,
                                    opX * 3.2f + bandSnap.bias, bandSnap.morph);

    const juce::Point<float> op (xToPx (opX), yToPx (opY));
    g.setColour (theme::accentSoft.withAlpha (0.22f));
    g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre (op));
    g.setColour (theme::accentSoft);
    g.fillEllipse (juce::Rectangle<float> (4.5f, 4.5f).withCentre (op));

    g.setColour (theme::textOff);
    g.setFont (theme::mono (7.5f));
    g.drawText ("-1", inside.withHeight (10).withY (inside.getBottom() - 10).toNearestInt(),
                juce::Justification::centredLeft, false);
    g.drawText ("+1", inside.withHeight (10).withY (inside.getBottom() - 10).toNearestInt(),
                juce::Justification::centredRight, false);

    // ---- live waveform ----------------------------------------------------
    theme::drawPlate (g, scope, theme::inset, theme::line, 5.0f);
    const auto wave = scope.reduced (8.0f);
    const int sw = proc.scopeWrite.load();

    auto drawWave = [&] (bool output, juce::Colour colour, float thickness, float alpha)
    {
        juce::Path p;
        for (int i = 0; i < proc.kScopeSize; ++i)
        {
            const int idx = (sw + i) % proc.kScopeSize;
            const float v = output ? proc.scopeOut[(size_t) idx].load()
                                   : proc.scopeIn[(size_t) idx].load();
            const float x = wave.getX() + wave.getWidth() * (float) i / (float) (proc.kScopeSize - 1);
            const float y = wave.getCentreY() - juce::jlimit (-1.5f, 1.5f, v) * 0.42f * wave.getHeight();

            if (i == 0) p.startNewSubPath (x, y);
            else        p.lineTo (x, y);
        }

        g.setColour (colour.withAlpha (alpha));
        g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    };

    g.setColour (theme::line.withAlpha (0.7f));
    g.drawHorizontalLine ((int) wave.getCentreY(), wave.getX(), wave.getRight());

    drawWave (false, theme::chaos, 1.2f, 0.45f);
    drawWave (true, theme::accent, 1.6f, 0.9f);

    g.setFont (theme::titleFont (7.0f));
    g.setColour (theme::chaos.withAlpha (0.9f));
    g.drawText ("IN", wave.withHeight (10).toNearestInt(), juce::Justification::topLeft, false);
    g.setColour (theme::accent);
    g.drawText ("OUT", wave.withHeight (10).withTrimmedLeft (20).toNearestInt(),
                juce::Justification::topLeft, false);
}

} // namespace contort
