#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <memory>

#include "Core/Params.h"
#include "Core/PresetManager.h"
#include "DSP/Engine.h"

//==============================================================================
class ContortProcessor : public juce::AudioProcessor
{
public:
    ContortProcessor();
    ~ContortProcessor() override = default;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ACNA CONTORT"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Init"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==========================================================================
    juce::AudioProcessorValueTreeState apvts;
    contort::ParamHandles   ph;
    contort::PresetManager  presets;

    // ---- UI telemetry -----------------------------------------------------
    static constexpr int kScopeSize = 512;
    static constexpr int kNumSpectrumBins = 96;

    std::array<std::atomic<float>, kScopeSize> scopeIn, scopeOut;
    std::atomic<int> scopeWrite { 0 };

    std::array<std::atomic<float>, kNumSpectrumBins> spectrumIn, spectrumOut;
    std::array<float, kNumSpectrumBins> spectrumFreqs {};

    std::atomic<float> inPeak[2];
    std::atomic<float> outPeak[2];
    std::array<std::atomic<float>, contort::kNumBands> bandEnergy;
    std::atomic<float> transient { 0.0f };
    std::atomic<float> chaosX { 0.0f }, chaosY { 0.0f };

    // ---- presets ----------------------------------------------------------
    int getNumFactoryPatches() const;
    juce::String getFactoryPatchName (int index) const;
    juce::String getFactoryPatchCategory (int index) const;
    void loadFactoryPatch (int index);

    int  getCurrentPatch() const noexcept { return currentPatch; }
    void setCurrentPatch (int i) noexcept { currentPatch = i; }

    void saveStateToTree (juce::ValueTree& root);
    void loadStateFromTree (const juce::ValueTree& root);

    /** The snapshot used by the editor to preview the current curve. */
    contort::Snapshot getSnapshot() const;

private:
    void buildSnapshot();
    void applyInitPatch();
    void rebuildAnalysisTables();
    void analyseSpectrum();
    void pushScopeAndAnalysis (const juce::AudioBuffer<float>& input,
                               const juce::AudioBuffer<float>& output, int n);

    //==========================================================================
    std::array<std::unique_ptr<contort::ContortEngine>, 4> engines;
    int   activeOversampling = 2;
    int   previousOversampling = -1;
    float oversampleFade = 1.0f;

    juce::AudioBuffer<float> workBuffer, fadeBuffer;
    contort::Snapshot snapshot;

    // Analysis
    juce::dsp::FFT fft { 11 };                 // 2048 points
    juce::AudioBuffer<float> analysisRing;     // 2 x 4096 (input, output)
    int analysisWrite = 0;
    int analysisCounter = 0;
    std::array<float, 2048> window {};
    std::array<float, 4096> fftData {};
    std::array<float, kNumSpectrumBins> smoothIn {}, smoothOut {};
    std::array<int, kNumSpectrumBins> binLo {}, binHi {};

    double currentSampleRate = 48000.0;
    int    currentBlockSize = 512;
    int    currentPatch = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ContortProcessor)
};
