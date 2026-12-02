#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

class ContortProcessor;

namespace contort
{

/** Factory patches plus user .contort files under Documents/ACNA Audio/CONTORT/Presets. */
class PresetManager
{
public:
    struct Entry
    {
        juce::String name;
        juce::String category;
        juce::File   file;
        bool         factory = true;
    };

    explicit PresetManager (ContortProcessor&);

    void rescan();
    const std::vector<Entry>& getEntries() const noexcept { return entries; }

    int  getCurrent() const noexcept { return current; }
    void setCurrentIndex (int index);
    bool loadIndex (int index);
    bool saveCurrent (const juce::String& name, const juce::String& category = "User");
    bool deleteIndex (int index);
    void step (int delta);

    juce::String currentName() const;
    juce::String currentCategory() const;

    static juce::File presetDirectory();

    std::function<void()> onChange;

private:
    ContortProcessor& proc;
    std::vector<Entry> entries;
    int current = 0;

    void rebuildIndex();
};

} // namespace contort
