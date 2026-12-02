#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

#include "UI/Theme.h"

namespace contort
{

//==============================================================================
/** Custom rotary control bound to an APVTS parameter. */
class Knob : public juce::Slider
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId,
          juce::String labelText, float diameter = 52.0f);

    void paint (juce::Graphics&) override;

    void setCompact (bool shouldBeCompact);
    void setBipolar (bool shouldBeBipolar);
    void setAccentColour (juce::Colour c);

    juce::String label;

private:
    juce::AudioProcessorValueTreeState& state;
    juce::String id;
    bool compact = false;
    bool bipolar = false;
    bool customAccent = false;
    juce::Colour accentOverride;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Knob)
};

//==============================================================================
class ParamChoice : public juce::ComboBox
{
public:
    ParamChoice (juce::AudioProcessorValueTreeState&, const juce::String& paramId);

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParamChoice)
};

//==============================================================================
class ParamToggle : public juce::Button
{
public:
    ParamToggle (juce::AudioProcessorValueTreeState&, const juce::String& paramId,
                 juce::String labelText, juce::Colour activeColour = {});
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attach;
    juce::String label;
    juce::Colour active;
    bool themedActive = true;
};

//==============================================================================
/** Small round LED toggle used for band enable. */
class LedToggle : public juce::Button
{
public:
    LedToggle (juce::AudioProcessorValueTreeState&, const juce::String& paramId,
               juce::String tooltipText, juce::Colour onColour = {});

    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attach;
    juce::Colour on;
    bool themedOn = true;
};

//==============================================================================
/** Horizontal labelled parameter strip. */
class ParamBar : public juce::Slider
{
public:
    ParamBar (juce::AudioProcessorValueTreeState&, const juce::String& paramId,
              juce::String labelText);
    void paint (juce::Graphics&) override;

    juce::String label;

private:
    juce::AudioProcessorValueTreeState& state;
    juce::String id;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParamBar)
};

//==============================================================================
class ChipButton : public juce::Button
{
public:
    explicit ChipButton (const juce::String& text, juce::Colour colour = {});
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    void setTint (juce::Colour colour);

    juce::Colour tint;
    bool filled = false;
    bool themedTint = true;
};

class ArrowButton : public juce::Button
{
public:
    explicit ArrowButton (bool pointsRight);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    bool right;
};

//==============================================================================
class LevelMeter : public juce::Component
{
public:
    void setLevel (float newLevel) { level = juce::jmax (newLevel, level * 0.84f); }
    void paint (juce::Graphics&) override;
    void setVertical (bool v) { vertical = v; }
    void setLabel (juce::String l) { label = std::move (l); }

private:
    float level = 0.0f;
    bool vertical = true;
    juce::String label;
};

//==============================================================================
class Section : public juce::Component
{
public:
    explicit Section (juce::String titleText) : title (std::move (titleText)) {}
    void paint (juce::Graphics&) override;
    juce::Rectangle<int> contentArea() const;

private:
    juce::String title;
};

} // namespace contort
