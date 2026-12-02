#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <functional>
#include <memory>

#include "UI/Widgets.h"

class ContortProcessor;

namespace contort
{

class BandStrip : public juce::Component
{
public:
    BandStrip (ContortProcessor&, int bandIndex);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

    void setSelected (bool shouldBeSelected);
    void setSingleMode (bool isSingle);

    std::function<void (int)> onSelected;

private:
    ContortProcessor& proc;
    int index;
    bool selected = false;
    bool singleMode = false;

    ParamChoice circuit;
    LedToggle   enable;
    ParamToggle solo, x2;

    std::array<std::unique_ptr<Knob>, 10> knobs;
    std::unique_ptr<ParamBar> characterBar, chaosBar;

    juce::Rectangle<int> headerBounds, circuitLabelBounds, circuitBounds;
};

} // namespace contort
