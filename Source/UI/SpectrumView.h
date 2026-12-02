#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class ContortProcessor;

namespace contort
{

class SpectrumView : public juce::Component
{
public:
    explicit SpectrumView (ContortProcessor&);

    void refresh() { repaint(); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

private:
    float xForFreq (float hz) const;
    float freqForX (float x) const;
    void  setFrequency (int which, float hz);

    ContortProcessor& proc;
    juce::Rectangle<float> plotArea;
    int dragging = -1;
};

} // namespace contort
