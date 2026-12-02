#include "UI/SpectrumView.h"
#include "UI/Theme.h"
#include "Plugin/PluginProcessor.h"

namespace contort
{

namespace
{
constexpr float kFMin = 30.0f;
constexpr float kFMax = 20000.0f;
}

SpectrumView::SpectrumView (ContortProcessor& p) : proc (p)
{
    setMouseCursor (juce::MouseCursor::NormalCursor);
}

float SpectrumView::xForFreq (float hz) const
{
    const float t = std::log (juce::jlimit (kFMin, kFMax, hz) / kFMin)
                    / std::log (kFMax / kFMin);
    return plotArea.getX() + t * plotArea.getWidth();
}

float SpectrumView::freqForX (float x) const
{
    const float t = juce::jlimit (0.0f, 1.0f, (x - plotArea.getX()) / juce::jmax (1.0f, plotArea.getWidth()));
    return kFMin * std::pow (kFMax / kFMin, t);
}

void SpectrumView::setFrequency (int which, float hz)
{
    const char* id = which == 0 ? "xLow" : "xHigh";
    if (auto* p = proc.apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (kFMin, kFMax, hz)));
}

void SpectrumView::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    const auto s = proc.getSnapshot();

    theme::drawPanel (g, bounds, "SPECTRUM", "INPUT / OUTPUT", true);

    auto content = bounds.reduced (12.0f);
    content.removeFromTop (24.0f);
    auto labels = content.removeFromBottom (14.0f);

    plotArea = content.reduced (4.0f, 2.0f);

    theme::drawPlate (g, plotArea, theme::inset, theme::line, 5.0f);

    if (plotArea.getWidth() < 20.0f || plotArea.getHeight() < 20.0f)
        return;

    auto yForDb = [&] (float db)
    {
        return plotArea.getY() + juce::jlimit (0.0f, 1.0f, (6.0f - db) / 96.0f) * plotArea.getHeight();
    };

    // ---- frequency grid ---------------------------------------------------
    const float gridFreqs[] { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f };
    const char* gridLabels[] { "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k" };

    for (int i = 0; i < 9; ++i)
    {
        const float x = xForFreq (gridFreqs[i]);
        g.setColour (theme::line.withAlpha (i % 3 == 0 ? 0.9f : 0.5f));
        g.drawVerticalLine ((int) x, plotArea.getY() + 2.0f, plotArea.getBottom() - 2.0f);

        g.setColour (theme::textOff);
        g.setFont (theme::mono (7.0f));
        g.drawText (gridLabels[i],
                    juce::Rectangle<float> (x - 18.0f, labels.getY(), 36.0f, labels.getHeight()),
                    juce::Justification::centred, false);
    }

    for (float db : { -60.0f, -40.0f, -20.0f, 0.0f })
    {
        const float y = yForDb (db);
        g.setColour (theme::line.withAlpha (db == 0.0f ? 0.9f : 0.45f));
        g.drawHorizontalLine ((int) y, plotArea.getX() + 2.0f, plotArea.getRight() - 2.0f);
    }

    // ---- band tints -------------------------------------------------------
    const float xLow = xForFreq (s.g.xLow);
    const float xHigh = xForFreq (s.g.xHigh);
    const bool multiBand = s.g.mode != 0;

    if (multiBand)
    {
        g.setColour (theme::chaos.withAlpha (0.045f));
        g.fillRect (juce::Rectangle<float> (plotArea.getX(), plotArea.getY(),
                                            xLow - plotArea.getX(), plotArea.getHeight()));
        g.setColour (theme::accent.withAlpha (0.05f));
        g.fillRect (juce::Rectangle<float> (xLow, plotArea.getY(),
                                            xHigh - xLow, plotArea.getHeight()));
        g.setColour (theme::cool.withAlpha (0.045f));
        g.fillRect (juce::Rectangle<float> (xHigh, plotArea.getY(),
                                            plotArea.getRight() - xHigh, plotArea.getHeight()));
    }

    // ---- curves -----------------------------------------------------------
    auto drawCurve = [&] (bool output, juce::Colour colour, float fillAlpha, float thickness)
    {
        juce::Path line, fill;
        const int n = proc.kNumSpectrumBins;

        for (int i = 0; i < n; ++i)
        {
            const float freq = proc.spectrumFreqs[(size_t) i];
            const float v = output ? proc.spectrumOut[(size_t) i].load()
                                   : proc.spectrumIn[(size_t) i].load();
            const float x = xForFreq (freq);
            const float db = -90.0f + v * 90.0f;
            const float y = yForDb (db);

            if (i == 0)
            {
                line.startNewSubPath (x, y);
                fill.startNewSubPath (x, plotArea.getBottom() - 2.0f);
                fill.lineTo (x, y);
            }
            else
            {
                line.lineTo (x, y);
                fill.lineTo (x, y);
            }
        }

        fill.lineTo (plotArea.getRight() - 2.0f, plotArea.getBottom() - 2.0f);
        fill.closeSubPath();

        g.setColour (colour.withAlpha (fillAlpha));
        g.fillPath (fill);
        g.setColour (colour.withAlpha (thickness > 1.0f ? 0.95f : 0.45f));
        g.strokePath (line, juce::PathStrokeType (thickness, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    };

    drawCurve (false, theme::chaos, 0.10f, 1.0f);
    drawCurve (true, theme::accent, 0.16f, 1.7f);

    // ---- crossover handles ------------------------------------------------
    if (multiBand)
    {
        auto drawHandle = [&] (float x, juce::Colour colour, const juce::String& label)
        {
            g.setColour (colour.withAlpha (0.7f));
            g.drawVerticalLine ((int) x, plotArea.getY(), plotArea.getBottom());

            juce::Path tri;
            tri.addTriangle (x - 5.0f, plotArea.getY() + 1.0f,
                             x + 5.0f, plotArea.getY() + 1.0f,
                             x, plotArea.getY() + 9.0f);
            g.setColour (colour);
            g.fillPath (tri);

            g.setColour (colour);
            g.setFont (theme::titleFont (7.0f));
            g.drawText (label, juce::Rectangle<float> (x - 26.0f, plotArea.getBottom() - 13.0f, 52.0f, 11.0f),
                        juce::Justification::centred, false);
        };

        drawHandle (xLow, theme::chaos, "");
        drawHandle (xHigh, theme::accent, "");

        g.setColour (theme::textDim);
        g.setFont (theme::titleFont (7.0f));
        g.drawText ("LOW", juce::Rectangle<float> (plotArea.getX(), plotArea.getY() + 11.0f,
                                                   juce::jmax (0.0f, xLow - plotArea.getX()), 10.0f),
                    juce::Justification::centred, false);
        g.drawText ("MID", juce::Rectangle<float> (xLow, plotArea.getY() + 11.0f,
                                                   juce::jmax (0.0f, xHigh - xLow), 10.0f),
                    juce::Justification::centred, false);
        g.drawText ("HIGH", juce::Rectangle<float> (xHigh, plotArea.getY() + 11.0f,
                                                    juce::jmax (0.0f, plotArea.getRight() - xHigh), 10.0f),
                    juce::Justification::centred, false);
    }
    else
    {
        g.setColour (theme::accent.withAlpha (0.75f));
        g.setFont (theme::titleFont (8.0f));
        g.drawText ("FULL BAND", juce::Rectangle<float> (plotArea.getX(), plotArea.getY() + 10.0f,
                                                          plotArea.getWidth(), 12.0f),
                    juce::Justification::centred, false);
    }
}

void SpectrumView::mouseDown (const juce::MouseEvent& e)
{
    const auto s = proc.getSnapshot();
    if (s.g.mode == 0)
        return;

    const float xl = xForFreq (s.g.xLow);
    const float xh = xForFreq (s.g.xHigh);
    const float mx = (float) e.position.x;

    const float dl = std::abs (mx - xl);
    const float dh = std::abs (mx - xh);

    dragging = dl < dh ? 0 : 1;
    setFrequency (dragging, freqForX (mx));
}

void SpectrumView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0)
        return;

    setFrequency (dragging, freqForX ((float) e.position.x));
}

void SpectrumView::mouseUp (const juce::MouseEvent&)
{
    dragging = -1;
}

void SpectrumView::mouseMove (const juce::MouseEvent& e)
{
    const auto s = proc.getSnapshot();
    const float mx = (float) e.position.x;
    const bool near = std::abs (mx - xForFreq (s.g.xLow)) < 10.0f
                      || std::abs (mx - xForFreq (s.g.xHigh)) < 10.0f;

    setMouseCursor (near ? juce::MouseCursor::LeftRightResizeCursor
                         : juce::MouseCursor::NormalCursor);
}

} // namespace contort
