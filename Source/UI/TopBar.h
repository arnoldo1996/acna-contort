#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

#include "UI/Widgets.h"

class ContortProcessor;

namespace contort
{

class TopBar : public juce::Component
{
public:
    explicit TopBar (ContortProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

    void setPreset (const juce::String& name, const juce::String& category);
    void setThemeName (const juce::String& name);

    std::function<void()> onPrev, onNext, onBrowse, onSave, onTheme;

private:
    ContortProcessor& proc;

    ArrowButton prev { false };
    ArrowButton next { true };
    ChipButton  browse { "INIT" };
    ChipButton  save { "SAVE" };
    ChipButton  themeButton { "THEME" };

    juce::String presetName { "Init" }, presetCategory { "Foundation" };
    juce::String themeLabel { "MOLTEN" };
};

} // namespace contort
