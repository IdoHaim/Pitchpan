#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

//==============================================================================
static juce::StringArray detectChoices()
{
    juce::StringArray s;
    for (int m = kDetectFirstNote; m <= kDetectLastNote; ++m)
        s.add (pp::noteName (m));
    return s;
}

APVTS::ParameterLayout PitchpanProcessor::createParameterLayout()
{
    APVTS::ParameterLayout layout;

    auto noteText = [] (int v, int) { return juce::String (pp::noteName (v)); };

    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { ParamIDs::center, 1 }, "Center Note", 0, 127, 60,
        juce::AudioParameterIntAttributes().withStringFromValueFunction (noteText)));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::span, 1 }, "Span", juce::NormalisableRange<float> (1.0f, 48.0f, 1.0f), 12.0f,
        juce::AudioParameterFloatAttributes().withLabel ("st")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " st"; })));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::width, 1 }, "Width", juce::NormalisableRange<float> (1.0f, 100.0f, 1.0f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + "%"; })));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::smooth, 1 }, "Smooth", juce::NormalisableRange<float> (0.0f, 500.0f, 1.0f, 0.5f), 40.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " ms"; })));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::gate, 1 }, "Gate", juce::NormalisableRange<float> (-60.0f, 0.0f, 0.5f), -40.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " dB"; })));

    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ParamIDs::loop, 1 },   "Loop",   false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ParamIDs::invert, 1 }, "Invert", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ParamIDs::bypass, 1 }, "Bypass", false));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::detectLow, 1 }, "Detect Low", detectChoices(), 28 - kDetectFirstNote));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::detectHigh, 1 }, "Detect High", detectChoices(), 84 - kDetectFirstNote));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::panLaw, 1 }, "Pan Law",
        juce::StringArray { "-3 dB", "-4.5 dB", "-6 dB", "0 dB" }, 0));

    return layout;
}

//==============================================================================
PitchpanProcessor::PitchpanProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PitchpanState", createParameterLayout())
{
    pCenter     = apvts.getRawParameterValue (ParamIDs::center);
    pSpan       = apvts.getRawParameterValue (ParamIDs::span);
    pWidth      = apvts.getRawParameterValue (ParamIDs::width);
    pSmooth     = apvts.getRawParameterValue (ParamIDs::smooth);
    pGate       = apvts.getRawParameterValue (ParamIDs::gate);
    pLoop       = apvts.getRawParameterValue (ParamIDs::loop);
    pInvert     = apvts.getRawParameterValue (ParamIDs::invert);
    pBypass     = apvts.getRawParameterValue (ParamIDs::bypass);
    pDetectLow  = apvts.getRawParameterValue (ParamIDs::detectLow);
    pDetectHigh = apvts.getRawParameterValue (ParamIDs::detectHigh);
    pPanLaw     = apvts.getRawParameterValue (ParamIDs::panLaw);
}

bool PitchpanProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    const auto in = layouts.getMainInputChannelSet();
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void PitchpanProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    detector.prepare (sampleRate);
    tracker.reset();
    pan = 0.0f;
}

//==============================================================================
void PitchpanProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels();

    if (buffer.getNumChannels() < 2)
        return;

    if (numIn == 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, numSamples);

    // parameters
    const int   center   = (int) pCenter->load();
    const float span     = pSpan->load();
    const float width    = pWidth->load() * 0.01f;
    const float smoothMs = pSmooth->load();
    const float gateDb   = pGate->load();
    const bool  loop     = pLoop->load() > 0.5f;
    const bool  invert   = pInvert->load() > 0.5f;
    const bool  bypassed = pBypass->load() > 0.5f;
    const auto  law      = (pp::PanLaw) juce::jlimit (0, 3, (int) pPanLaw->load());

    const int lowNote  = kDetectFirstNote + (int) pDetectLow->load();
    const int highNote = kDetectFirstNote + (int) pDetectHigh->load();
    detector.setRange (pp::noteToHz (juce::jmin (lowNote, highNote) - 0.5),
                       pp::noteToHz (juce::jmax (lowNote, highNote) + 0.5));

    const float coeff = smoothMs < 0.5f ? 1.0f
                                        : (float) (1.0 - std::exp (-1.0 / (smoothMs * 0.001 * currentSampleRate)));

    auto* left  = buffer.getWritePointer (0);
    auto* right = buffer.getWritePointer (1);

    bool gateOpen = uiTracking.load (std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i)
    {
        const float mono = 0.5f * (left[i] + right[i]);

        if (detector.process (mono))
        {
            const auto& r = detector.getResult();
            uiInputDb.store ((float) r.levelDb, std::memory_order_relaxed);
            gateOpen = r.levelDb > gateDb && r.voiced;

            if (gateOpen)
            {
                const double midi = pp::hzToNote (r.frequency);
                const int note = tracker.update (midi);
                uiNote.store (note, std::memory_order_relaxed);
                uiFrequency.store ((float) r.frequency, std::memory_order_relaxed);
                uiCents.store (note >= 0 ? (float) ((midi - note) * 100.0) : 0.0f, std::memory_order_relaxed);
            }
            else
            {
                tracker.clearPending(); // hold the last note while the gate is closed
            }
        }

        // target follows the stable note (and responds to knob moves immediately)
        const int note = tracker.getCurrent();
        float target = pan;
        if (bypassed)
            target = 0.0f;
        else if (note >= 0)
            target = pp::mapNoteToPan (note, center, span, width, loop, invert);

        pan += (target - pan) * coeff;

        float gL, gR;
        pp::panGains (pan, law, gL, gR);
        left[i]  *= gL;
        right[i] *= gR;
    }

    uiTracking.store (gateOpen && ! bypassed, std::memory_order_relaxed);
    uiPan.store (pan, std::memory_order_relaxed);
}

//==============================================================================
juce::AudioProcessorEditor* PitchpanProcessor::createEditor()
{
    return new PitchpanEditor (*this);
}

juce::AudioProcessorParameter* PitchpanProcessor::getBypassParameter() const
{
    return apvts.getParameter (ParamIDs::bypass);
}

int PitchpanProcessor::getNumPrograms()                         { return PresetManager::getNumFactoryPresets(); }
int PitchpanProcessor::getCurrentProgram()                      { return juce::jmax (0, presets.getCurrentFactoryIndex()); }
void PitchpanProcessor::setCurrentProgram (int index)           { presets.loadFactory (index); }
const juce::String PitchpanProcessor::getProgramName (int index) { return PresetManager::getFactoryName (index); }

void PitchpanProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", presets.getCurrentName(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PitchpanProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            apvts.replaceState (tree);
            presets.setCurrentName (tree.getProperty ("presetName", "Default").toString());
        }
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PitchpanProcessor();
}
