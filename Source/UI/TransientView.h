#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

class ContortProcessor;

namespace contort
{

class TransientView : public juce::Component
{
public:
    explicit TransientView (ContortProcessor&);

    void refresh();
    void paint (juce::Graphics&) override;

private:
    ContortProcessor& proc;

    static constexpr int kHistory = 128;
    std::array<float, kHistory> history {};
    int pos = 0;
};

} // namespace contort
