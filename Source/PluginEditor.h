#pragma once

#include "PluginProcessor.h"
#include "PitchpanUI.h"

class PitchpanEditor final : public juce::AudioProcessorEditor,
                             private juce::Timer
{
public:
    explicit PitchpanEditor (PitchpanProcessor&);
    ~PitchpanEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void showSaveDialog();
    void showSettingsMenu();
    void setupCombo (juce::ComboBox&, const juce::String& paramID,
                     std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>&);

    PitchpanProcessor& processor;
    PitchpanLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };

    // header
    IconButton prevPreset { IconButton::Icon::left,  "Previous preset" };
    IconButton nextPreset { IconButton::Icon::right, "Next preset" };
    IconButton savePreset { IconButton::Icon::save,  "Save preset" };
    IconButton settings   { IconButton::Icon::gear,  "Settings" };
    IconButton bypass     { IconButton::Icon::power, "Bypass" };
    juce::Label presetName;

    // displays
    NoteDisplay noteDisplay;
    PanHistory panHistory;
    InputMeter inputMeter;

    // controls
    CenterNoteControl center;
    ModuleKnob span, width, smooth, gate;
    juce::ToggleButton loop { "Loop" }, invert { "Invert" };

    juce::ComboBox detectLow, detectHigh, panLaw;

    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<ButtonAttachment> loopAtt, invertAtt, bypassAtt;
    std::unique_ptr<ComboAttachment> detectLowAtt, detectHighAtt, panLawAtt;

    std::unique_ptr<juce::AlertWindow> saveDialog;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PitchpanEditor)
};
