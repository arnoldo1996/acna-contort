#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

#include "Core/Chaos.h"

class ContortProcessor;

namespace contort
{

class ChaosView : public juce::Component
{
public:
    explicit ChaosView (ContortProcessor&);

    void refresh();
    void paint (juce::Graphics&) override;

private:
    juce::Point<float> project() const;
    void pushPoint (juce::Point<float> p);

    ContortProcessor& proc;
    ChaosEngine engine;

    static constexpr int kTrail = 720;
    std::array<juce::Point<float>, kTrail> trail {};
    int trailPos = 0;
    int trailCount = 0;
    int activeSystem = -1;
    int frame = 0;

    float viewCX = 0.0f, viewCY = 0.0f, viewHalfX = 1.1f, viewHalfY = 1.1f;
    bool  viewReady = false;
};

} // namespace contort
