#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <functional>
#include <vector>

namespace Theme
{
    const juce::Colour body          { 0xff1b1c20 };
    const juce::Colour module        { 0xff22242a };
    const juce::Colour moduleBorder  { 0xff2e3036 };
    const juce::Colour well          { 0xff17181b };
    const juce::Colour display       { 0xff141518 };
    const juce::Colour control       { 0xff2a2c32 };
    const juce::Colour controlBorder { 0xff3a3d44 };
    const juce::Colour knobBody      { 0xff2c2f35 };
    const juce::Colour knobRim       { 0xff3f434b };
    const juce::Colour track         { 0xff33363d };
    const juce::Colour accent        { 0xff5dcaa5 };
    const juce::Colour accentDim     { 0xff1f3a32 };
    const juce::Colour accentText    { 0xff9fe1cb };
    const juce::Colour accentDark    { 0xff04342c };
    const juce::Colour amber         { 0xffef9f27 };
    const juce::Colour text          { 0xffe8e8e6 };
    const juce::Colour textMuted     { 0xff8b8e96 };
    const juce::Colour textDim       { 0xff6b6e76 };
    const juce::Colour buttonText    { 0xffb9bcc3 };
}

namespace Fonts
{
    juce::Font ui (float height, bool bold = false);
    juce::Font mono (float height, bool bold = false);
    juce::Font caps (float height);     // small letter-spaced labels
}

void drawModule (juce::Graphics& g, juce::Rectangle<float> r);
void drawCapsLabel (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> r,
                    juce::Justification j = juce::Justification::centred);

//==============================================================================
class PitchpanLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    PitchpanLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;

    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;

    void drawCallOutBoxBackground (juce::CallOutBox&, juce::Graphics&, const juce::Path&, juce::Image&) override;
    int getCallOutBoxBorderSize (const juce::CallOutBox&) override { return 14; }
};

//==============================================================================
class IconButton final : public juce::Button
{
public:
    enum class Icon { left, right, save, gear, power };

    IconButton (Icon i, const juce::String& tooltipText, bool framed = true);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    Icon icon;
    bool framed;
};

//==============================================================================
class NoteDisplay final : public juce::Component
{
public:
    void setState (int note, float hz, float cents, bool tracking);
    void paint (juce::Graphics&) override;

private:
    int note = -1;
    float hz = 0.0f, cents = 0.0f;
    bool tracking = false;
};

//==============================================================================
class PanHistory final : public juce::Component
{
public:
    PanHistory();
    void push (float pan, float width, bool bypassed);
    void paint (juce::Graphics&) override;

private:
    std::vector<float> history;
    int head = 0;
    float width = 1.0f, current = 0.0f;
    bool bypassed = false;
};

//==============================================================================
class InputMeter final : public juce::Component
{
public:
    void setLevels (float levelDb, float gateDb);
    void paint (juce::Graphics&) override;

private:
    float level = -120.0f, gate = -40.0f;
};

//==============================================================================
class ModuleKnob final : public juce::Component
{
public:
    ModuleKnob (juce::AudioProcessorValueTreeState&, const juce::String& paramID,
                const juce::String& title, juce::Colour arcColour);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::String title;
    juce::Slider slider;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

//==============================================================================
class NotePicker final : public juce::Component
{
public:
    NotePicker (int initialNote, std::function<void (int)> onPick);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<int> keyboardArea() const;
    juce::Rectangle<int> octaveButton (int index) const;
    juce::Path keyShape (int pitchClass) const;

    int note;
    std::function<void (int)> onPick;
};

//==============================================================================
class CenterNoteControl final : public juce::Component
{
public:
    explicit CenterNoteControl (juce::RangedAudioParameter& param);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void setNote (int n);
    void openPicker();

    class NoteButton final : public juce::Button
    {
    public:
        NoteButton() : juce::Button ("note") {}
        void paintButton (juce::Graphics&, bool highlighted, bool down) override;
        juce::String noteText;
    };

    int note = 60;
    IconButton down { IconButton::Icon::left,  "Lower center note", false };
    IconButton up   { IconButton::Icon::right, "Raise center note", false };
    NoteButton noteButton;
    juce::ParameterAttachment attachment;
};
