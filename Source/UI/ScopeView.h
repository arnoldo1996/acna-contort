#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class ContortProcessor;

namespace contort
{

class ScopeView : public juce::Component
{
public:
    explicit ScopeView (ContortProcessor&);

    void setBand (int index) { band = juce::jlimit (0, 2, index); repaint(); }
    int  getBand() const noexcept { return band; }

    void refresh() { repaint(); }
    void paint (juce::Graphics&) override;

private:
    ContortProcessor& proc;
    int band = 0;
};

} // namespace contort
