#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

// Factory presets + user presets saved as files in
// Documents/Pitchpan/Presets/*.pitchpan
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& state);

    static int getNumFactoryPresets();
    static juce::String getFactoryName (int index);
    static juce::File getPresetFolder();

    juce::StringArray getAllNames();          // factory first, then user presets
    void loadByIndex (int index);             // index into getAllNames()
    void loadFactory (int index);
    void loadNext();
    void loadPrevious();
    bool save (const juce::String& name);
    void resetToDefault();

    juce::String getCurrentName() const;
    void setCurrentName (const juce::String& name);
    int getCurrentFactoryIndex() const;

private:
    void setParam (const juce::String& id, float value);
    juce::Array<juce::File> getUserFiles() const;
    int getCurrentIndex();

    juce::AudioProcessorValueTreeState& apvts;
    mutable juce::CriticalSection lock;
    juce::String currentName { "Default" };
};
