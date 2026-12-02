#include "UI/Theme.h"

namespace contort::theme
{

static juce::Path platePath (juce::Rectangle<float> r, float cut)
{
    cut = juce::jlimit (0.0f, juce::jmin (r.getWidth(), r.getHeight()) * 0.28f, cut);

    juce::Path p;
    p.startNewSubPath (r.getX() + cut, r.getY());
    p.lineTo (r.getRight() - cut, r.getY());
    p.lineTo (r.getRight(), r.getY() + cut);
    p.lineTo (r.getRight(), r.getBottom() - cut);
    p.lineTo (r.getRight() - cut, r.getBottom());
    p.lineTo (r.getX() + cut, r.getBottom());
    p.lineTo (r.getX(), r.getBottom() - cut);
    p.lineTo (r.getX(), r.getY() + cut);
    p.closeSubPath();
    return p;
}

void drawPlate (juce::Graphics& g, juce::Rectangle<float> bounds,
                juce::Colour fill, juce::Colour outline, float cut)
{
    const auto p = platePath (bounds.reduced (0.5f), cut);
    g.setColour (fill);
    g.fillPath (p);
    g.setColour (outline);
    g.strokePath (p, juce::PathStrokeType (1.0f));
}

void drawPanel (juce::Graphics& g, juce::Rectangle<float> bounds,
                const juce::String& title, const juce::String& right, bool accentEdge)
{
    drawPlate (g, bounds, panel, line, 10.0f);

    // subtle top sheen
    g.setGradientFill (juce::ColourGradient (panelAlt.withAlpha (0.55f), bounds.getX(),
                                             bounds.getY(),
                                             juce::Colours::transparentBlack, bounds.getX(),
                                             bounds.getY() + 42.0f, false));
    g.fillRect (bounds.reduced (1.0f).withHeight (42.0f));

    if (accentEdge)
    {
        g.setColour (accent.withAlpha (0.9f));
        g.fillRect (bounds.getX() + 12.0f, bounds.getY() + 0.5f,
                    juce::jmin (46.0f, bounds.getWidth() * 0.2f), 2.0f);
    }

    if (title.isNotEmpty())
    {
        g.setColour (textDim);
        g.setFont (titleFont (9.0f));
        g.drawText (title.toUpperCase(), bounds.reduced (14.0f, 0.0f).withHeight (26.0f),
                    juce::Justification::centredLeft, false);
    }

    if (right.isNotEmpty())
    {
        g.setColour (textOff);
        g.setFont (font (8.5f));
        g.drawText (right, bounds.reduced (14.0f, 0.0f).withHeight (26.0f),
                    juce::Justification::centredRight, false);
    }

    g.setColour (line);
    g.fillRect (bounds.getX() + 12.0f, bounds.getY() + 25.5f,
                bounds.getWidth() - 24.0f, 1.0f);
}

void drawHeader (juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title,
                 const juce::String& right)
{
    g.setColour (textDim);
    g.setFont (titleFont (9.0f));
    g.drawText (title.toUpperCase(), bounds.reduced (14, 0),
                juce::Justification::centredLeft, false);

    if (right.isNotEmpty())
    {
        g.setColour (textOff);
        g.setFont (font (8.5f));
        g.drawText (right, bounds.reduced (14, 0),
                    juce::Justification::centredRight, false);
    }
}

void drawChip (juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& label,
               juce::Colour colour, bool filled)
{
    const auto r = bounds.toFloat();
    const auto p = platePath (r, 4.0f);

    if (filled)
    {
        g.setColour (colour);
        g.fillPath (p);
    }
    else
    {
        g.setColour (colour.withAlpha (0.07f));
        g.fillPath (p);
        g.setColour (colour.withAlpha (0.55f));
        g.strokePath (p, juce::PathStrokeType (1.0f));
    }

    g.setColour (filled ? ink : colour);
    g.setFont (titleFont (8.5f));
    g.drawText (label, bounds, juce::Justification::centred, false);
}

void drawGrid (juce::Graphics& g, juce::Rectangle<float> bounds, int cols, int rows,
               juce::Colour colour, float alpha)
{
    g.setColour (colour.withAlpha (alpha * 0.5f));

    for (int i = 1; i < cols; ++i)
    {
        const float x = bounds.getX() + bounds.getWidth() * (float) i / (float) cols;
        g.drawVerticalLine ((int) x, bounds.getY(), bounds.getBottom());
    }

    for (int i = 1; i < rows; ++i)
    {
        const float y = bounds.getY() + bounds.getHeight() * (float) i / (float) rows;
        g.drawHorizontalLine ((int) y, bounds.getX(), bounds.getRight());
    }
}

//==============================================================================
Lnf::Lnf()
    : LookAndFeel_V4 (getDarkColourScheme())
{
    refreshColours();
    setColour (juce::ResizableWindow::backgroundColourId, bg);
    setColour (juce::DocumentWindow::textColourId, text);

    setColour (juce::PopupMenu::backgroundColourId, panelAlt);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::headerTextColourId, textDim);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.16f));
    setColour (juce::PopupMenu::highlightedTextColourId, accentSoft);

    setColour (juce::ComboBox::backgroundColourId, inset);
    setColour (juce::ComboBox::outlineColourId, line);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::arrowColourId, accent);
    setColour (juce::ComboBox::focusedOutlineColourId, accent);

    setColour (juce::TextButton::buttonColourId, panelAlt);
    setColour (juce::TextButton::buttonOnColourId, accent.withAlpha (0.18f));
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, accentSoft);

    setColour (juce::Slider::thumbColourId, accent);
    setColour (juce::Slider::trackColourId, accentDim);
    setColour (juce::Slider::backgroundColourId, inset);
    setColour (juce::Slider::rotarySliderFillColourId, accent);
    setColour (juce::Slider::rotarySliderOutlineColourId, line);

    setColour (juce::Label::textColourId, text);
    setColour (juce::TextEditor::backgroundColourId, inset);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::outlineColourId, line);
    setColour (juce::TextEditor::focusedOutlineColourId, accent);
    setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.25f));

    setColour (juce::ListBox::backgroundColourId, inset);
    setColour (juce::ListBox::outlineColourId, line);
    setColour (juce::ListBox::textColourId, text);

    setColour (juce::ScrollBar::thumbColourId, lineStrong);
    setColour (juce::ScrollBar::trackColourId, inset);

    setColour (juce::TooltipWindow::backgroundColourId, panelAlt);
    setColour (juce::TooltipWindow::textColourId, text);
}

void Lnf::refreshColours()
{
    setColour (juce::ResizableWindow::backgroundColourId, bg);
    setColour (juce::DocumentWindow::textColourId, text);

    setColour (juce::PopupMenu::backgroundColourId, panelAlt);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::headerTextColourId, textDim);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.16f));
    setColour (juce::PopupMenu::highlightedTextColourId, accentSoft);

    setColour (juce::ComboBox::backgroundColourId, inset);
    setColour (juce::ComboBox::outlineColourId, line);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::arrowColourId, accent);
    setColour (juce::ComboBox::focusedOutlineColourId, accent);

    setColour (juce::TextButton::buttonColourId, panelAlt);
    setColour (juce::TextButton::buttonOnColourId, accent.withAlpha (0.18f));
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, accentSoft);

    setColour (juce::Slider::thumbColourId, accent);
    setColour (juce::Slider::trackColourId, accentDim);
    setColour (juce::Slider::backgroundColourId, inset);
    setColour (juce::Slider::rotarySliderFillColourId, accent);
    setColour (juce::Slider::rotarySliderOutlineColourId, line);

    setColour (juce::Label::textColourId, text);
    setColour (juce::TextEditor::backgroundColourId, inset);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::outlineColourId, line);
    setColour (juce::TextEditor::focusedOutlineColourId, accent);
    setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.25f));

    setColour (juce::ListBox::backgroundColourId, inset);
    setColour (juce::ListBox::outlineColourId, line);
    setColour (juce::ListBox::textColourId, text);

    setColour (juce::ScrollBar::thumbColourId, lineStrong);
    setColour (juce::ScrollBar::trackColourId, inset);

    setColour (juce::TooltipWindow::backgroundColourId, panelAlt);
    setColour (juce::TooltipWindow::textColourId, text);
}

void Lnf::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                const juce::Colour& background, bool highlighted, bool down)
{
    if (background.isTransparent())
        return;

    auto b = button.getLocalBounds().toFloat().reduced (0.5f);
    auto fill = background;

    if (down)
        fill = fill.brighter (0.14f);
    else if (highlighted)
        fill = fill.brighter (0.07f);

    drawPlate (g, b, fill, line, 4.0f);

    if (button.getToggleState())
    {
        g.setColour (accent);
        g.fillRect (b.getX() + 4.0f, b.getBottom() - 2.5f, b.getWidth() - 8.0f, 2.0f);
    }
}

void Lnf::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                        int buttonX, int buttonY, int buttonW, int buttonH,
                        juce::ComboBox& box)
{
    juce::ignoreUnused (isButtonDown, buttonX, buttonY, buttonW, buttonH);

    auto b = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    drawPlate (g, b, inset, box.hasKeyboardFocus (true) ? accent.withAlpha (0.7f) : line, 4.0f);

    g.setColour (accent.withAlpha (0.85f));
    g.fillRect (b.getX() + 3.0f, b.getY() + 4.0f, 2.0f, b.getHeight() - 8.0f);

    juce::Path arrow;
    const float ax = b.getRight() - 14.0f;
    const float ay = b.getCentreY() - 1.0f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.5f);
    g.setColour (accent);
    g.fillPath (arrow);
}

void Lnf::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                            float sliderPos, float minSliderPos, float maxSliderPos,
                            juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearHorizontal && style != juce::Slider::LinearBar)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos,
                                          minSliderPos, maxSliderPos, style, slider);
        return;
    }

    juce::ignoreUnused (minSliderPos, maxSliderPos);

    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    auto track = b.withSizeKeepingCentre (b.getWidth(), 4.0f);

    g.setColour (inset);
    g.fillRect (track);
    g.setColour (line);
    g.drawRect (track, 1.0f);

    const float t = juce::jlimit (0.0f, 1.0f, (sliderPos - (float) x) / juce::jmax (1.0f, (float) width));
    g.setColour (slider.isEnabled() ? accentDim : lineStrong);
    g.fillRect (track.withWidth (track.getWidth() * t));

    auto thumb = juce::Rectangle<float> (3.0f, 13.0f)
                     .withCentre ({ juce::jlimit (b.getX() + 1.5f, b.getRight() - 1.5f, sliderPos),
                                    b.getCentreY() });
    g.setColour (slider.isEnabled() ? accent : lineStrong);
    g.fillRect (thumb);
}

void Lnf::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                             bool isSeparator, bool isActive, bool isHighlighted,
                             bool isTicked, bool hasSubMenu, const juce::String& itemText,
                             const juce::String& shortcutKeyText,
                             const juce::Drawable* icon, const juce::Colour* textColour)
{
    juce::ignoreUnused (textColour);

    if (isSeparator)
    {
        g.setColour (line);
        g.fillRect (area.reduced (8, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }

    auto r = area.reduced (4, 1);
    auto content = area;

    if (isHighlighted && isActive)
    {
        g.setColour (accent.withAlpha (0.14f));
        g.fillRect (r);
        g.setColour (accent);
        g.fillRect (r.getX(), r.getY() + 2, 2, r.getHeight() - 4);
    }

    if (icon != nullptr && ! hasSubMenu)
    {
        auto iconArea = content.removeFromLeft (22).toFloat();
        icon->drawWithin (g, iconArea, juce::RectanglePlacement::centred, 1.0f);
    }

    g.setColour (isActive ? text : textOff);
    g.setFont (font (12.0f, isTicked));
    g.drawText (itemText, content.reduced (10, 0), juce::Justification::centredLeft, true);

    if (isTicked)
    {
        g.setColour (accent);
        g.fillEllipse ((float) content.getRight() - 14.0f, (float) content.getCentreY() - 2.5f,
                       5.0f, 5.0f);
    }

    if (shortcutKeyText.isNotEmpty())
    {
        g.setColour (textOff);
        g.setFont (mono (10.0f));
        g.drawText (shortcutKeyText, content.reduced (10, 0),
                    juce::Justification::centredRight, false);
    }
}

} // namespace contort::theme
