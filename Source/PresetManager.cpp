#include "PresetManager.h"

namespace
{
struct FactoryPreset
{
    const char* name;
    int center;
    float span, width, smooth;
    bool loop;
};

const FactoryPreset factoryPresets[] =
{
    { "Default",        60, 12.0f, 100.0f,  40.0f, false },
    { "Wide melody",    60,  7.0f, 100.0f,  80.0f, false },
    { "Subtle drift",   60, 12.0f,  30.0f, 250.0f, false },
    { "Ping-pong lead", 60,  4.0f, 100.0f,  20.0f, true  },
};

const char* const presetExtension = ".pitchpan";
}

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state) : apvts (state) {}

int PresetManager::getNumFactoryPresets()   { return (int) std::size (factoryPresets); }

juce::String PresetManager::getFactoryName (int index)
{
    return juce::isPositiveAndBelow (index, getNumFactoryPresets()) ? factoryPresets[index].name : "";
}

juce::File PresetManager::getPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("Pitchpan").getChildFile ("Presets");
}

juce::Array<juce::File> PresetManager::getUserFiles() const
{
    auto files = getPresetFolder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + presetExtension);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getFileNameWithoutExtension().compareIgnoreCase (b.getFileNameWithoutExtension()) < 0; });
    return files;
}

juce::StringArray PresetManager::getAllNames()
{
    juce::StringArray names;
    for (auto& p : factoryPresets)
        names.add (p.name);
    for (auto& f : getUserFiles())
        names.add (f.getFileNameWithoutExtension());
    return names;
}

void PresetManager::setParam (const juce::String& id, float value)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
}

void PresetManager::resetToDefault()
{
    for (auto* p : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->getParameterID() != "bypass")
            {
                rp->beginChangeGesture();
                rp->setValueNotifyingHost (rp->getDefaultValue());
                rp->endChangeGesture();
            }
    setCurrentName ("Default");
}

void PresetManager::loadFactory (int index)
{
    if (! juce::isPositiveAndBelow (index, getNumFactoryPresets()))
        return;

    resetToDefault();
    const auto& p = factoryPresets[index];
    setParam ("center", (float) p.center);
    setParam ("span",   p.span);
    setParam ("width",  p.width);
    setParam ("smooth", p.smooth);
    setParam ("loop",   p.loop ? 1.0f : 0.0f);
    setCurrentName (p.name);
}

void PresetManager::loadByIndex (int index)
{
    if (index < getNumFactoryPresets())
    {
        loadFactory (index);
        return;
    }

    auto files = getUserFiles();
    const int userIndex = index - getNumFactoryPresets();
    if (! juce::isPositiveAndBelow (userIndex, files.size()))
        return;

    if (auto xml = juce::XmlDocument::parse (files[userIndex]))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.hasType (apvts.state.getType()))
        {
            const bool wasBypassed = apvts.getRawParameterValue ("bypass")->load() > 0.5f;
            apvts.replaceState (tree);
            setParam ("bypass", wasBypassed ? 1.0f : 0.0f); // presets never change bypass
            setCurrentName (files[userIndex].getFileNameWithoutExtension());
        }
    }
}

int PresetManager::getCurrentIndex()
{
    return getAllNames().indexOf (getCurrentName());
}

void PresetManager::loadNext()
{
    const int n = getAllNames().size();
    loadByIndex ((getCurrentIndex() + 1 + n) % n);
}

void PresetManager::loadPrevious()
{
    const int n = getAllNames().size();
    const int cur = getCurrentIndex();
    loadByIndex (cur < 0 ? 0 : (cur - 1 + n) % n);
}

bool PresetManager::save (const juce::String& rawName)
{
    auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty())
        return false;

    auto folder = getPresetFolder();
    if (! folder.createDirectory())
        return false;

    auto state = apvts.copyState();
    if (auto xml = state.createXml())
    {
        if (xml->writeTo (folder.getChildFile (name + presetExtension)))
        {
            setCurrentName (name);
            return true;
        }
    }
    return false;
}

juce::String PresetManager::getCurrentName() const
{
    const juce::ScopedLock sl (lock);
    return currentName;
}

void PresetManager::setCurrentName (const juce::String& name)
{
    const juce::ScopedLock sl (lock);
    currentName = name;
}

int PresetManager::getCurrentFactoryIndex() const
{
    const auto name = getCurrentName();
    for (int i = 0; i < getNumFactoryPresets(); ++i)
        if (name == factoryPresets[i].name)
            return i;
    return -1;
}
