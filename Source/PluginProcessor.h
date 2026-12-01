#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PitchpanDSP.h"
#include "PresetManager.h"

namespace ParamIDs
{
    inline const juce::String center     { "center" };
    inline const juce::String span       { "span" };
    inline const juce::String width      { "width" };
    inline const juce::String smooth     { "smooth" };
    inline const juce::String gate       { "gate" };
    inline const juce::String loop       { "loop" };
    inline const juce::String invert     { "invert" };
    inline const juce::String bypass     { "bypass" };
    inline const juce::String detectLow  { "detectLow" };
    inline const juce::String detectHigh { "detectHigh" };
    inline const juce::String panLaw     { "panLaw" };
}

// Detection range choices: MIDI notes 24 (C0) .. 108 (C7)
constexpr int kDetectFirstNote = 24;
constexpr int kDetectLastNote  = 108;

class PitchpanProcessor final : public juce::AudioProcessor
{
public:
    PitchpanProcessor();
    ~PitchpanProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                     { return true; }

    const juce::String getName() const override         { return "Pitchpan"; }
    bool acceptsMidi() const override                   { return false; }
    bool producesMidi() const override                  { return false; }
    bool isMidiEffect() const override                  { return false; }
    double getTailLengthSeconds() const override        { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets { apvts };

    // Values published for the editor (written on the audio thread)
    std::atomic<int>   uiNote       { -1 };
    std::atomic<float> uiFrequency  { 0.0f };
    std::atomic<float> uiCents      { 0.0f };
    std::atomic<float> uiInputDb    { -120.0f };
    std::atomic<float> uiPan        { 0.0f };
    std::atomic<bool>  uiTracking   { false };

private:
    std::atomic<float>* pCenter = nullptr;
    std::atomic<float>* pSpan = nullptr;
    std::atomic<float>* pWidth = nullptr;
    std::atomic<float>* pSmooth = nullptr;
    std::atomic<float>* pGate = nullptr;
    std::atomic<float>* pLoop = nullptr;
    std::atomic<float>* pInvert = nullptr;
    std::atomic<float>* pBypass = nullptr;
    std::atomic<float>* pDetectLow = nullptr;
    std::atomic<float>* pDetectHigh = nullptr;
    std::atomic<float>* pPanLaw = nullptr;

    pp::PitchDetector detector;
    pp::NoteTracker tracker;
    double currentSampleRate = 48000.0;
    float pan = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PitchpanProcessor)
};
