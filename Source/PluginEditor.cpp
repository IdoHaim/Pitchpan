#include "PluginEditor.h"

using namespace juce;

static constexpr int editorW = 640, editorH = 384;

PitchpanEditor::PitchpanEditor (PitchpanProcessor& p)
    : AudioProcessorEditor (p),
      processor (p),
      center (*p.apvts.getParameter (ParamIDs::center)),
      span   (p.apvts, ParamIDs::span,   "Span",   Theme::accent),
      width  (p.apvts, ParamIDs::width,  "Width",  Theme::accent),
      smooth (p.apvts, ParamIDs::smooth, "Smooth", Theme::accent),
      gate   (p.apvts, ParamIDs::gate,   "Gate",   Theme::amber)
{
    setLookAndFeel (&lnf);

    for (auto* c : std::initializer_list<Component*> { &prevPreset, &nextPreset, &savePreset, &settings, &bypass,
                                                       &presetName, &noteDisplay, &panHistory, &inputMeter, &center,
                                                       &span, &width, &smooth, &gate, &loop, &invert,
                                                       &detectLow, &detectHigh, &panLaw })
        addAndMakeVisible (c);

    // header
    presetName.setJustificationType (Justification::centred);
    presetName.setFont (Fonts::mono (12.5f));
    presetName.setColour (Label::textColourId, Theme::text);
    presetName.setColour (Label::backgroundColourId, Theme::well);
    presetName.setColour (Label::outlineColourId, Theme::controlBorder);
    presetName.setTooltip ("Current preset");

    prevPreset.onClick = [this] { processor.presets.loadPrevious(); };
    nextPreset.onClick = [this] { processor.presets.loadNext(); };
    savePreset.onClick = [this] { showSaveDialog(); };
    settings.onClick   = [this] { showSettingsMenu(); };

    bypass.setClickingTogglesState (true);
    bypassAtt = std::make_unique<ButtonAttachment> (p.apvts, ParamIDs::bypass, bypass);

    // toggles
    loop.setTooltip ("Past the edge, keep moving back towards the other side");
    invert.setTooltip ("Swap left and right");
    loopAtt   = std::make_unique<ButtonAttachment> (p.apvts, ParamIDs::loop, loop);
    invertAtt = std::make_unique<ButtonAttachment> (p.apvts, ParamIDs::invert, invert);

    // footer
    setupCombo (detectLow,  ParamIDs::detectLow,  detectLowAtt);
    setupCombo (detectHigh, ParamIDs::detectHigh, detectHighAtt);
    setupCombo (panLaw,     ParamIDs::panLaw,     panLawAtt);
    detectLow.setTooltip ("Lowest note to listen for");
    detectHigh.setTooltip ("Highest note to listen for");
    panLaw.setTooltip ("Level change when panned to the side");

    // children were created before our look-and-feel was set: let them rebuild (e.g. slider text boxes)
    sendLookAndFeelChange();

    setSize (editorW, editorH);
    startTimerHz (30);
}

PitchpanEditor::~PitchpanEditor()
{
    stopTimer();
    if (saveDialog != nullptr)
        saveDialog->setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void PitchpanEditor::setupCombo (ComboBox& box, const String& paramID, std::unique_ptr<ComboAttachment>& att)
{
    if (auto* choice = dynamic_cast<AudioParameterChoice*> (processor.apvts.getParameter (paramID)))
        box.addItemList (choice->choices, 1);
    att = std::make_unique<ComboAttachment> (processor.apvts, paramID, box);
}

//==============================================================================
void PitchpanEditor::paint (Graphics& g)
{
    g.fillAll (Theme::body);

    // logo
    const Rectangle<float> logo (16.0f, 15.0f, 22.0f, 22.0f);
    g.setColour (Theme::accent);
    g.drawEllipse (logo.reduced (1.0f), 1.5f);
    Path wave;
    wave.startNewSubPath (logo.getX() + 4.0f, logo.getCentreY());
    wave.quadraticTo (logo.getX() + 7.5f, logo.getY() + 4.0f, logo.getCentreX(), logo.getCentreY());
    wave.quadraticTo (logo.getX() + 14.5f, logo.getBottom() - 4.0f, logo.getRight() - 4.0f, logo.getCentreY());
    g.strokePath (wave, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));

    g.setFont (Fonts::ui (18.0f, true));
    const float pitchW = GlyphArrangement::getStringWidth (g.getCurrentFont(), "Pitch");
    g.setColour (Theme::text);
    g.drawText ("Pitch", Rectangle<float> (46.0f, 12.0f, pitchW + 2.0f, 28.0f), Justification::centredLeft, false);
    g.setColour (Theme::accent);
    g.drawText ("pan", Rectangle<float> (46.0f + pitchW, 12.0f, 60.0f, 28.0f), Justification::centredLeft, false);

    // footer
    g.setColour (Theme::moduleBorder);
    g.fillRect (16, 336, editorW - 32, 1);
    drawCapsLabel (g, "Detect", { 16, 346, 56, 26 }, Justification::centredLeft);
    g.setColour (Theme::textDim);
    g.setFont (Fonts::ui (13.0f));
    g.drawText (String::fromUTF8 ("\xe2\x80\x93"), Rectangle<int> (146, 346, 16, 26), Justification::centred, false);
    drawCapsLabel (g, "Pan law", { 252, 346, 62, 26 }, Justification::centredLeft);
    g.setColour (Theme::textDim);
    g.setFont (Fonts::mono (11.0f));
    g.drawText ("v" + String (JucePlugin_VersionString) + String::fromUTF8 (" \xc2\xb7 ") + "VST3",
                Rectangle<int> (editorW - 136, 346, 120, 26), Justification::centredRight, false);
}

void PitchpanEditor::resized()
{
    // header
    const int presetBlockW = 28 + 4 + 160 + 4 + 28 + 4 + 28;
    int x = (editorW - presetBlockW) / 2;
    prevPreset.setBounds (x, 12, 28, 28);  x += 32;
    presetName.setBounds (x, 12, 160, 28); x += 164;
    nextPreset.setBounds (x, 12, 28, 28);  x += 32;
    savePreset.setBounds (x, 12, 28, 28);
    bypass.setBounds (editorW - 16 - 28, 12, 28, 28);
    settings.setBounds (editorW - 16 - 28 - 4 - 28, 12, 28, 28);

    // displays
    noteDisplay.setBounds (16, 54, 118, 140);
    inputMeter.setBounds (editorW - 16 - 46, 54, 46, 140);
    panHistory.setBounds (144, 54, inputMeter.getX() - 10 - 144, 140);

    // controls
    const int rowY = 204, rowH = 122;
    center.setBounds (16, rowY, 110, rowH);
    const int togglesW = 84;
    const int knobsX = 134, knobsRight = editorW - 16 - togglesW - 8;
    const int knobW = (knobsRight - knobsX - 3 * 8) / 4;
    span.setBounds   (knobsX,                    rowY, knobW, rowH);
    width.setBounds  (knobsX + (knobW + 8),      rowY, knobW, rowH);
    smooth.setBounds (knobsX + (knobW + 8) * 2,  rowY, knobW, rowH);
    gate.setBounds   (knobsX + (knobW + 8) * 3,  rowY, knobW, rowH);
    const int tx = editorW - 16 - togglesW;
    loop.setBounds   (tx, rowY + rowH / 2 - 38, togglesW, 32);
    invert.setBounds (tx, rowY + rowH / 2 + 6,  togglesW, 32);

    // footer
    detectLow.setBounds  (74, 346, 70, 26);
    detectHigh.setBounds (164, 346, 70, 26);
    panLaw.setBounds     (318, 346, 90, 26);
}

//==============================================================================
void PitchpanEditor::timerCallback()
{
    const bool bypassed = processor.apvts.getRawParameterValue (ParamIDs::bypass)->load() > 0.5f;

    noteDisplay.setState (processor.uiNote.load(), processor.uiFrequency.load(),
                          processor.uiCents.load(), processor.uiTracking.load());

    panHistory.push (processor.uiPan.load(),
                     processor.apvts.getRawParameterValue (ParamIDs::width)->load() * 0.01f,
                     bypassed);

    inputMeter.setLevels (processor.uiInputDb.load(),
                          processor.apvts.getRawParameterValue (ParamIDs::gate)->load());

    const auto name = processor.presets.getCurrentName();
    if (presetName.getText() != name)
        presetName.setText (name, dontSendNotification);
}

void PitchpanEditor::showSaveDialog()
{
    if (saveDialog != nullptr)
        saveDialog->setLookAndFeel (nullptr);

    saveDialog = std::make_unique<AlertWindow> ("Save preset", "Name this preset:",
                                                MessageBoxIconType::NoIcon, this);
    saveDialog->setLookAndFeel (&lnf);
    saveDialog->addTextEditor ("name", processor.presets.getCurrentName());
    saveDialog->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    saveDialog->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));

    SafePointer<PitchpanEditor> safeThis (this);
    saveDialog->enterModalState (true, ModalCallbackFunction::create ([safeThis] (int result)
    {
        if (safeThis == nullptr || safeThis->saveDialog == nullptr)
            return;

        auto& dialog = *safeThis->saveDialog;
        dialog.setVisible (false);

        if (result == 1)
        {
            const auto name = dialog.getTextEditorContents ("name");
            if (! safeThis->processor.presets.save (name))
                AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Pitchpan",
                                                  "Couldn't save the preset. Try another name.");
        }
    }), false);
}

void PitchpanEditor::showSettingsMenu()
{
    PopupMenu menu;
    menu.setLookAndFeel (&lnf);

    auto names = processor.presets.getAllNames();
    PopupMenu presetsMenu;
    const auto current = processor.presets.getCurrentName();
    for (int i = 0; i < names.size(); ++i)
    {
        if (i == PresetManager::getNumFactoryPresets() && names.size() > i)
            presetsMenu.addSeparator();
        presetsMenu.addItem (100 + i, names[i], true, names[i] == current);
    }

    menu.addSubMenu ("Presets", presetsMenu);
    menu.addItem (1, "Reset to default");
    menu.addItem (2, "Open presets folder");
    menu.addSeparator();
    menu.addItem (3, "Pitchpan v" + String (JucePlugin_VersionString), false, false);

    SafePointer<PitchpanEditor> safeThis (this);
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (&settings),
                        [safeThis] (int result)
    {
        if (safeThis == nullptr)
            return;
        auto& presets = safeThis->processor.presets;

        if (result == 1)
            presets.resetToDefault();
        else if (result == 2)
        {
            auto folder = PresetManager::getPresetFolder();
            folder.createDirectory();
            folder.startAsProcess();
        }
        else if (result >= 100)
            presets.loadByIndex (result - 100);
    });
}
