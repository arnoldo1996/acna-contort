#include "UI/Widgets.h"

#include <cmath>

namespace contort
{

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
            juce::String labelText, float diameter)
    : state (apvts), label (std::move (labelText))
{
    id = paramId;

    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                         juce::MathConstants<float>::pi * 2.75f, true);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setVelocityBasedMode (false);
    setMouseDragSensitivity (160);
    setWantsKeyboardFocus (false);

    if (auto* p = state.getParameter (id))
    {
        setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        setTooltip (p->getName (64));
    }

    attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, *this);
    setSize ((int) diameter, (int) diameter + 30);
}

void Knob::setCompact (bool shouldBeCompact)
{
    compact = shouldBeCompact;
    repaint();
}

void Knob::setBipolar (bool shouldBeBipolar)
{
    bipolar = shouldBeBipolar;
    repaint();
}

void Knob::setAccentColour (juce::Colour c)
{
    accentOverride = c;
    customAccent = true;
    repaint();
}

void Knob::paint (juce::Graphics& g)
{
    const juce::Colour accent = customAccent ? accentOverride : theme::accent;
    auto area = getLocalBounds().toFloat();
    const float d = juce::jmin (area.getWidth(), compact ? area.getHeight()
                                                         : area.getHeight() - 30.0f);
    const auto circle = juce::Rectangle<float> (d, d)
                            .withCentre ({ area.getCentreX(),
                                           compact ? area.getCentreY()
                                                   : area.getY() + d * 0.5f });

    const float radius = d * 0.5f - 3.5f;
    const auto centre = circle.getCentre();
    const float a0 = juce::MathConstants<float>::pi * 1.25f;
    const float a1 = juce::MathConstants<float>::pi * 2.75f;
    const float t = juce::jlimit (0.0f, 1.0f, (float) valueToProportionOfLength (getValue()));
    const float angle = a0 + t * (a1 - a0);

    // face
    juce::ColourGradient face (theme::panelAlt.brighter (0.06f), centre.x, circle.getY(),
                               theme::inset, centre.x, circle.getBottom(), false);
    g.setGradientFill (face);
    g.fillEllipse (circle);
    g.setColour (theme::line);
    g.drawEllipse (circle, 1.0f);

    // inner bevel
    g.setColour (theme::line.withAlpha (0.8f));
    g.drawEllipse (circle.reduced (4.5f), 1.0f);

    // ticks
    for (int i = 0; i <= 10; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 10.0f;
        const float r1 = radius + 1.0f;
        const float r2 = radius + (i % 5 == 0 ? 5.0f : 3.0f);
        g.setColour (theme::lineStrong.withAlpha (i % 5 == 0 ? 0.95f : 0.55f));
        g.drawLine (centre.x + std::cos (a) * r1, centre.y + std::sin (a) * r1,
                    centre.x + std::cos (a) * r2, centre.y + std::sin (a) * r2, 1.0f);
    }

    // track
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, a0, a1 - a0, true);
    g.setColour (theme::lineStrong);
    g.strokePath (track, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // value arc
    const float fromAngle = bipolar ? (a0 + a1) * 0.5f : a0;
    const float span = angle - fromAngle;

    if (std::abs (span) > 0.004f)
    {
        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f,
                           juce::jmin (fromAngle, angle),
                           std::abs (span), true);

        g.setColour (accent.withAlpha (0.18f));
        g.strokePath (arc, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
        g.setColour (isEnabled() ? accent : theme::lineStrong);
        g.strokePath (arc, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    }

    // pointer
    juce::Path pointer;
    pointer.startNewSubPath (centre.x + std::cos (angle) * radius * 0.34f,
                             centre.y + std::sin (angle) * radius * 0.34f);
    pointer.lineTo (centre.x + std::cos (angle) * radius * 0.80f,
                    centre.y + std::sin (angle) * radius * 0.80f);
    g.setColour (isEnabled() ? theme::text : theme::textOff);
    g.strokePath (pointer, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

    // hub
    g.setColour (accent.withAlpha (isEnabled() ? 0.9f : 0.35f));
    g.fillEllipse (juce::Rectangle<float> (3.2f, 3.2f).withCentre (centre));

    if (compact)
        return;

    auto textArea = area.removeFromBottom (30.0f);

    g.setColour (isEnabled() ? theme::textDim : theme::textOff);
    g.setFont (theme::titleFont (8.0f));
    g.drawText (label.toUpperCase(), textArea.removeFromTop (13.0f).toNearestInt(),
                juce::Justification::centred, false);

    juce::String valueText;

    if (auto* p = state.getParameter (id))
        valueText = p->getCurrentValueAsText();

    g.setColour (isEnabled() ? theme::text : theme::textOff);
    g.setFont (theme::mono (9.0f));
    g.drawText (valueText, textArea.toNearestInt(), juce::Justification::centred, false);
}

//==============================================================================
ParamChoice::ParamChoice (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId)
{
    if (auto* p = apvts.getParameter (paramId))
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p))
            for (int i = 0; i < choice->choices.size(); ++i)
                addItem (choice->choices[i], i + 1);

        setTooltip (p->getName (64));
    }

    attach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, paramId, *this);
    setWantsKeyboardFocus (false);
}

//==============================================================================
ParamToggle::ParamToggle (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                          juce::String labelText, juce::Colour activeColour)
    : juce::Button (paramId), label (std::move (labelText)), active (activeColour)
{
    setClickingTogglesState (true);
    setWantsKeyboardFocus (false);

    themedActive = activeColour.isTransparent();
    if (themedActive)
        active = theme::accent;

    if (auto* p = apvts.getParameter (paramId))
        setTooltip (p->getName (64));

    attach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, paramId, *this);
}

void ParamToggle::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto b = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();
    const juce::Colour activeCol = themedActive ? theme::accent : active;

    auto fill = on ? activeCol.withAlpha (0.16f) : theme::inset;
    if (highlighted)
        fill = fill.brighter (0.05f);
    if (down)
        fill = fill.brighter (0.08f);

    theme::drawPlate (g, b, fill, on ? activeCol.withAlpha (0.8f) : theme::line, 4.0f);

    g.setColour (on ? activeCol : theme::textDim);
    g.setFont (theme::titleFont (8.5f));
    g.drawText (label, getLocalBounds(), juce::Justification::centred, false);
}

//==============================================================================
LedToggle::LedToggle (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                      juce::String tooltipText, juce::Colour onColour)
    : juce::Button (paramId), on (onColour)
{
    setClickingTogglesState (true);
    setTooltip (tooltipText);
    setWantsKeyboardFocus (false);

    themedOn = onColour.isTransparent();
    if (themedOn)
        on = theme::accent;

    attach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, paramId, *this);
}

void LedToggle::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    juce::ignoreUnused (down);
    auto b = getLocalBounds().toFloat();
    const auto dot = juce::Rectangle<float> (9.0f, 9.0f).withCentre (b.getCentre());
    const bool state = getToggleState();
    const juce::Colour onCol = themedOn ? theme::accent : on;

    if (state)
    {
        g.setColour (onCol.withAlpha (0.22f));
        g.fillEllipse (dot.expanded (4.0f));
        g.setColour (onCol);
    }
    else
    {
        g.setColour (theme::inset);
    }

    g.fillEllipse (dot);
    g.setColour (state ? onCol.brighter (0.4f) : theme::lineStrong);
    g.drawEllipse (dot, 1.0f);

    if (highlighted)
    {
        g.setColour (theme::text.withAlpha (0.10f));
        g.fillEllipse (b);
    }
}

//==============================================================================
ParamBar::ParamBar (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                    juce::String labelText)
    : state (apvts), label (std::move (labelText))
{
    id = paramId;
    setSliderStyle (juce::Slider::LinearHorizontal);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setWantsKeyboardFocus (false);

    if (auto* p = state.getParameter (id))
        setTooltip (p->getName (64));

    attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, *this);
}

void ParamBar::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    auto labelArea = area.removeFromTop (12.0f);
    auto valueArea = labelArea;

    g.setColour (isEnabled() ? theme::textDim : theme::textOff);
    g.setFont (theme::titleFont (7.5f));
    g.drawText (label.toUpperCase(), labelArea.toNearestInt(),
                juce::Justification::centredLeft, false);

    juce::String valueText;
    if (auto* p = state.getParameter (id))
        valueText = p->getCurrentValueAsText();

    g.setColour (isEnabled() ? theme::text : theme::textOff);
    g.setFont (theme::mono (8.0f));
    g.drawText (valueText, valueArea.toNearestInt(),
                juce::Justification::centredRight, false);

    const float t = juce::jlimit (0.0f, 1.0f, (float) valueToProportionOfLength (getValue()));
    auto track = area.withTrimmedTop (4.0f).withHeight (3.0f);

    g.setColour (theme::inset);
    g.fillRect (track);
    g.setColour (theme::line);
    g.drawRect (track, 1.0f);

    g.setColour (isEnabled() ? theme::accentDim : theme::lineStrong);
    g.fillRect (track.withWidth (track.getWidth() * t));

    g.setColour (isEnabled() ? theme::accent : theme::lineStrong);
    g.fillRect (track.getX() + track.getWidth() * t - 1.0f, track.getY() - 2.0f,
                2.5f, track.getHeight() + 4.0f);
}

//==============================================================================
ChipButton::ChipButton (const juce::String& text, juce::Colour colour)
    : juce::Button (text), tint (colour)
{
    themedTint = colour.isTransparent();
    if (themedTint)
        tint = theme::accent;

    setWantsKeyboardFocus (false);
}

void ChipButton::setTint (juce::Colour colour)
{
    tint = colour;
    themedTint = false;
    repaint();
}

void ChipButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto b = getLocalBounds().toFloat().reduced (0.5f);
    const juce::Colour c = themedTint ? theme::accent : tint;
    auto fill = filled ? c.withAlpha (0.85f) : theme::panelAlt;

    if (highlighted)
        fill = fill.brighter (0.06f);
    if (down)
        fill = fill.brighter (0.10f);

    theme::drawPlate (g, b, fill, filled ? c : theme::line, 4.0f);

    if (! filled && getToggleState())
    {
        g.setColour (c);
        g.fillRect (b.getX() + 4.0f, b.getBottom() - 2.0f, b.getWidth() - 8.0f, 2.0f);
    }

    g.setColour (filled ? theme::ink : (getToggleState() ? c : theme::text));
    g.setFont (theme::titleFont (8.5f));
    g.drawText (getButtonText(), getLocalBounds(), juce::Justification::centred, false);
}

ArrowButton::ArrowButton (bool pointsRight)
    : juce::Button (pointsRight ? "next" : "prev"), right (pointsRight)
{
    setWantsKeyboardFocus (false);
}

void ArrowButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto b = getLocalBounds().toFloat().reduced (0.5f);
    theme::drawPlate (g, b, highlighted ? theme::panelAlt.brighter (0.05f) : theme::panelAlt,
                      theme::line, 4.0f);

    juce::Path p;
    const float cx = b.getCentreX(), cy = b.getCentreY();
    if (right)
        p.addTriangle (cx - 3.0f, cy - 5.0f, cx + 4.0f, cy, cx - 3.0f, cy + 5.0f);
    else
        p.addTriangle (cx + 3.0f, cy - 5.0f, cx - 4.0f, cy, cx + 3.0f, cy + 5.0f);

    g.setColour (down ? theme::accentSoft : theme::textDim);
    g.fillPath (p);
}

//==============================================================================
void LevelMeter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    if (vertical)
    {
        g.setColour (theme::inset);
        g.fillRect (b);
        g.setColour (theme::line);
        g.drawRect (b, 1.0f);

        const int segments = 22;
        const float gap = 1.5f;
        const float segH = (b.getHeight() - 6.0f - gap * (segments - 1)) / segments;
        const float lit = juce::jlimit (0.0f, 1.0f, level);

        for (int i = 0; i < segments; ++i)
        {
            const float y = b.getBottom() - 3.0f - (i + 1) * segH - i * gap;
            const bool on = (float) i / segments < lit;
            auto c = on ? theme::accent : theme::line.withAlpha (0.55f);

            if (i > segments * 0.82f) c = on ? theme::danger : theme::line.withAlpha (0.4f);
            else if (i > segments * 0.66f) c = on ? theme::warn : theme::line.withAlpha (0.45f);

            g.setColour (c);
            g.fillRect (b.getX() + 2.5f, y, b.getWidth() - 5.0f, segH);
        }
    }
    else
    {
        g.setColour (theme::inset);
        g.fillRect (b);
        g.setColour (theme::line);
        g.drawRect (b, 1.0f);

        const float t = juce::jlimit (0.0f, 1.0f, level);
        juce::ColourGradient grad (theme::ok, b.getX(), b.getCentreY(),
                                   theme::danger, b.getRight(), b.getCentreY(), false);
        g.setGradientFill (grad);
        g.fillRect (b.reduced (2.0f).withWidth ((b.getWidth() - 4.0f) * t));
    }
}

//==============================================================================
void Section::paint (juce::Graphics& g)
{
    theme::drawPanel (g, getLocalBounds().toFloat(), title);
}

juce::Rectangle<int> Section::contentArea() const
{
    return getLocalBounds().reduced (12).withTrimmedTop (18);
}

} // namespace contort

