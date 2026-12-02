#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

#include "UI/Widgets.h"

class ContortProcessor;

namespace contort
{

class PresetBrowser : public juce::Component,
                      private juce::ListBoxModel
{
public:
    explicit PresetBrowser (ContortProcessor&);

    void show();
    void hide();

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

    std::function<void()> onClose;

private:
    int  getNumRows() override;
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
    void selectedRowsChanged (int lastRowSelected) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;

    void loadSelected();
    void saveAs();
    void deleteSelected();
    void close();

    ContortProcessor& proc;

    juce::ListBox list { "presets", this };
    juce::TextEditor nameEditor;
    ChipButton loadButton { "LOAD" };
    ChipButton saveButton { "SAVE AS" };
    ChipButton deleteButton { "DELETE" };
    ChipButton closeButton { "CLOSE" };

    juce::Rectangle<int> panelBounds;
    int selected = -1;
};

} // namespace contort
