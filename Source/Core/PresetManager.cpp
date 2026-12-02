#include "Core/PresetManager.h"
#include "Plugin/PluginProcessor.h"

#include "AcnaUserPaths.h"

namespace contort
{

PresetManager::PresetManager (ContortProcessor& p) : proc (p)
{
    rescan();
}

juce::File PresetManager::presetDirectory()
{
    return acna::userpaths::presets ("CONTORT");
}

void PresetManager::rescan()
{
    rebuildIndex();
    if (onChange) onChange();
}

void PresetManager::rebuildIndex()
{
    entries.clear();

    for (int i = 0; i < proc.getNumFactoryPatches(); ++i)
        entries.push_back ({ proc.getFactoryPatchName (i), proc.getFactoryPatchCategory (i), {}, true });

    auto dir = presetDirectory();
    if (dir.isDirectory())
    {
        juce::Array<juce::File> files;
        files.addArray (dir.findChildFiles (juce::File::findFiles, false, "*.contort"));

        for (auto& f : files)
        {
            Entry e;
            e.name = f.getFileNameWithoutExtension();
            e.category = "User";
            e.file = f;
            e.factory = false;

            if (auto xml = juce::XmlDocument::parse (f))
                if (xml->hasTagName ("CONTORT"))
                    e.category = xml->getStringAttribute ("category", "User");

            entries.push_back (std::move (e));
        }
    }

    current = juce::jlimit (0, juce::jmax (0, (int) entries.size() - 1), current);
}

void PresetManager::setCurrentIndex (int index)
{
    current = juce::jlimit (0, juce::jmax (0, (int) entries.size() - 1), index);
    if (onChange) onChange();
}

bool PresetManager::loadIndex (int index)
{
    if (index < 0 || index >= (int) entries.size())
        return false;

    const auto& e = entries[(size_t) index];

    if (e.factory)
    {
        proc.loadFactoryPatch (index);
    }
    else
    {
        auto xml = juce::XmlDocument::parse (e.file);
        if (xml == nullptr || ! xml->hasTagName ("CONTORT"))
            return false;

        auto tree = juce::ValueTree::fromXml (*xml);
        if (! tree.isValid())
            return false;

        proc.loadStateFromTree (tree);
    }

    current = index;
    if (onChange) onChange();
    return true;
}

bool PresetManager::saveCurrent (const juce::String& name, const juce::String& category)
{
    if (name.trim().isEmpty())
        return false;

    auto dir = presetDirectory();
    if (! dir.createDirectory())
        return false;

    juce::ValueTree root ("CONTORT");
    root.setProperty ("category", category, nullptr);
    proc.saveStateToTree (root);

    auto file = dir.getChildFile (juce::File::createLegalFileName (name.trim()) + ".contort");
    auto xml = root.createXml();
    if (xml == nullptr || ! xml->writeTo (file))
        return false;

    rebuildIndex();

    for (size_t i = 0; i < entries.size(); ++i)
        if (! entries[i].factory && entries[i].file == file)
            current = (int) i;

    if (onChange) onChange();
    return true;
}

bool PresetManager::deleteIndex (int index)
{
    if (index < 0 || index >= (int) entries.size() || entries[(size_t) index].factory)
        return false;

    if (! entries[(size_t) index].file.deleteFile())
        return false;

    rebuildIndex();
    if (onChange) onChange();
    return true;
}

void PresetManager::step (int delta)
{
    if (entries.empty())
        return;

    const int n = (int) entries.size();
    loadIndex ((current + delta + n) % n);
}

juce::String PresetManager::currentName() const
{
    if (current >= 0 && current < (int) entries.size())
        return entries[(size_t) current].name;
    return "-";
}

juce::String PresetManager::currentCategory() const
{
    if (current >= 0 && current < (int) entries.size())
        return entries[(size_t) current].category;
    return "-";
}

} // namespace contort
