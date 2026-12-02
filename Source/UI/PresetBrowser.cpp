#include "UI/PresetBrowser.h"
#include "Plugin/PluginProcessor.h"

namespace contort
{

PresetBrowser::PresetBrowser (ContortProcessor& p) : proc (p)
{
    setVisible (false);

    addAndMakeVisible (list);
    list.setRowHeight (32);
    list.setColour (juce::ListBox::backgroundColourId, theme::inset);
    list.setOutlineThickness (1);

    addAndMakeVisible (nameEditor);
    nameEditor.setTextToShowWhenEmpty ("Preset name", theme::textOff);
    nameEditor.setFont (theme::font (13.0f));
    nameEditor.setJustification (juce::Justification::centredLeft);
    nameEditor.setIndents (8, 0);
    nameEditor.setColour (juce::TextEditor::backgroundColourId, theme::inset);
    nameEditor.setColour (juce::TextEditor::outlineColourId, theme::lineStrong);
    nameEditor.setColour (juce::TextEditor::focusedOutlineColourId, theme::accent);
    nameEditor.onReturnKey = [this] { saveAs(); };

    addAndMakeVisible (loadButton);
    addAndMakeVisible (saveButton);
    addAndMakeVisible (deleteButton);
    addAndMakeVisible (closeButton);

    loadButton.onClick = [this] { loadSelected(); };
    saveButton.onClick = [this] { saveAs(); };
    deleteButton.onClick = [this] { deleteSelected(); };
    closeButton.onClick = [this] { close(); };
}

void PresetBrowser::show()
{
    proc.presets.rescan();
    list.updateContent();

    const int current = proc.presets.getCurrent();
    if (current >= 0 && current < (int) proc.presets.getEntries().size())
        list.selectRow (current, true);

    selected = current;
    nameEditor.setText (proc.presets.currentName(), false);

    setVisible (true);
    toFront (true);
    grabKeyboardFocus();
    list.grabKeyboardFocus();
}

void PresetBrowser::hide()
{
    setVisible (false);
}

void PresetBrowser::close()
{
    setVisible (false);
    if (onClose)
        onClose();
}

void PresetBrowser::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.72f));

    const auto b = panelBounds.toFloat();
    theme::drawPanel (g, b, "PRESET LIBRARY", "FACTORY + USER", true);

    auto info = panelBounds.reduced (18);
    info.removeFromTop (32);
    auto countRow = info.removeFromTop (18);

    const auto& entries = proc.presets.getEntries();
    int factory = 0, user = 0;
    for (const auto& e : entries)
        (e.factory ? factory : user)++;

    g.setColour (theme::textOff);
    g.setFont (theme::mono (8.5f));
    g.drawText ("Presets live in Documents/ACNA Audio/CONTORT/Presets",
                countRow, juce::Justification::centredLeft, false);
    g.drawText (juce::String (factory) + " FACTORY   " + juce::String (user) + " USER",
                countRow, juce::Justification::centredRight, false);

    g.setColour (theme::textOff);
    g.setFont (theme::font (8.5f));
    g.drawText ("Double-click to load. SAVE AS writes a .contort file.",
                panelBounds.reduced (18).removeFromBottom (16),
                juce::Justification::centredLeft, false);
}

void PresetBrowser::resized()
{
    panelBounds = juce::Rectangle<int> (juce::jmin (650, getWidth() - 80),
                                        juce::jmin (600, getHeight() - 80))
                       .withCentre (getLocalBounds().getCentre());

    auto r = panelBounds.reduced (18);
    r.removeFromTop (32);
    r.removeFromTop (20);

    r.removeFromBottom (14);          // hint
    r.removeFromBottom (4);
    auto buttons = r.removeFromBottom (30);
    r.removeFromBottom (8);
    auto nameRow = r.removeFromBottom (30);
    r.removeFromBottom (8);

    list.setBounds (r);

    nameEditor.setBounds (nameRow);

    loadButton.setBounds (buttons.removeFromLeft (74));
    buttons.removeFromLeft (6);
    saveButton.setBounds (buttons.removeFromLeft (84));
    buttons.removeFromLeft (6);
    deleteButton.setBounds (buttons.removeFromLeft (84));
    buttons.removeFromRight (74);
    closeButton.setBounds (buttons.removeFromRight (74).withTrimmedLeft (6));
}

void PresetBrowser::mouseDown (const juce::MouseEvent& e)
{
    if (! panelBounds.contains (e.getPosition()))
        close();
}

bool PresetBrowser::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        close();
        return true;
    }

    return false;
}

int PresetBrowser::getNumRows()
{
    return (int) proc.presets.getEntries().size();
}

void PresetBrowser::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool isSelected)
{
    const auto& entries = proc.presets.getEntries();
    if (row < 0 || row >= (int) entries.size())
        return;

    const auto& e = entries[(size_t) row];
    auto r = juce::Rectangle<int> (0, 0, width, height);

    if (isSelected)
    {
        g.setColour (theme::accent.withAlpha (0.12f));
        g.fillRect (r);
        g.setColour (theme::accent);
        g.fillRect (r.getX(), r.getY() + 4, 2, r.getHeight() - 8);
    }
    else if (row % 2 == 1)
    {
        g.setColour (theme::panelAlt.withAlpha (0.35f));
        g.fillRect (r);
    }

    g.setColour (isSelected ? theme::text : theme::textDim);
    g.setFont (theme::font (12.5f, isSelected));
    g.drawText (e.name, r.reduced (14, 0).withTrimmedRight (110),
                juce::Justification::centredLeft, true);

    g.setColour (e.factory ? theme::textOff : theme::chaos);
    g.setFont (theme::titleFont (7.5f));
    g.drawText ((e.factory ? "FACTORY  /  " : "USER  /  ") + e.category.toUpperCase(),
                r.reduced (14, 0), juce::Justification::centredRight, false);
}

void PresetBrowser::selectedRowsChanged (int lastRowSelected)
{
    selected = lastRowSelected;
}

void PresetBrowser::listBoxItemDoubleClicked (int row, const juce::MouseEvent&)
{
    selected = row;
    loadSelected();
}

void PresetBrowser::loadSelected()
{
    if (selected < 0)
        selected = list.getSelectedRow();

    if (proc.presets.loadIndex (selected))
    {
        close();
    }
}

void PresetBrowser::saveAs()
{
    auto name = nameEditor.getText().trim();
    if (name.isEmpty())
        name = proc.presets.currentName() + " Copy";

    if (proc.presets.saveCurrent (name, "User"))
    {
        list.updateContent();
        for (int i = 0; i < (int) proc.presets.getEntries().size(); ++i)
            if (! proc.presets.getEntries()[(size_t) i].factory
                && proc.presets.getEntries()[(size_t) i].name == name)
                selected = i;

        list.selectRow (selected, true);
    }
}

void PresetBrowser::deleteSelected()
{
    if (selected < 0)
        selected = list.getSelectedRow();

    if (proc.presets.deleteIndex (selected))
    {
        selected = juce::jlimit (0, juce::jmax (0, (int) proc.presets.getEntries().size() - 1), selected);
        list.updateContent();
        list.selectRow (selected, true);
    }
}

} // namespace contort
