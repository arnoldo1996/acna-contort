#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <memory>

#include "UI/Theme.h"
#include "UI/Widgets.h"
#include "Core/Params.h"
#include "UI/TopBar.h"
#include "UI/BandStrip.h"
#include "UI/ScopeView.h"
#include "UI/ChaosView.h"
#include "UI/TransientView.h"
#include "UI/SpectrumView.h"
#include "UI/PresetBrowser.h"

class ContortProcessor;

//==============================================================================
class ContortEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
{
public:
    explicit ContortEditor (ContortProcessor&);
    ~ContortEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    /** Open the preset library (used by the browser button and UI preview). */
    void showPresetBrowser();

private:
    void timerCallback() override;
    void applyTheme (int index);
    void updateLabels();
    void updateMode();
    void selectBand (int index);
    void cycleTheme();

    ContortProcessor& proc;
    contort::theme::Lnf lnf;

    contort::TopBar top;
    std::array<std::unique_ptr<contort::BandStrip>, contort::kNumBands> bands;

    contort::ScopeView     scope;
    contort::ChaosView     chaosView;
    contort::TransientView transientView;
    contort::SpectrumView  spectrumView;
    contort::PresetBrowser browser;

    contort::Knob mixKnob, outputKnob, widthKnob;
    contort::ParamChoice modeChoice, oversampleChoice;
    contort::ParamToggle limiterToggle, autoGainToggle;

    juce::TooltipWindow tooltips { this, 700 };
    juce::Rectangle<int> globalBounds;

    int selectedBand = 0;
    int appliedTheme = -1;
    int lastMode = -1;
    juce::String lastPreset;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ContortEditor)
};
