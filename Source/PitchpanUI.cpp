#include "PitchpanUI.h"
#include "PitchpanDSP.h"

using namespace juce;

//==============================================================================
Font Fonts::ui (float h, bool bold)
{
    return Font (FontOptions (h, bold ? Font::bold : Font::plain));
}

Font Fonts::mono (float h, bool bold)
{
    return Font (FontOptions (Font::getDefaultMonospacedFontName(), h, bold ? Font::bold : Font::plain));
}

Font Fonts::caps (float h)
{
    return Font (FontOptions (h, Font::plain)).withExtraKerningFactor (0.08f);
}

void drawModule (Graphics& g, Rectangle<float> r)
{
    g.setColour (Theme::module);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (Theme::moduleBorder);
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
}

void drawCapsLabel (Graphics& g, const String& text, Rectangle<int> r, Justification j)
{
    g.setColour (Theme::textMuted);
    g.setFont (Fonts::caps (11.0f));
    g.drawText (text.toUpperCase(), r, j, false);
}

static Path chevron (Rectangle<float> r, bool pointsLeft)
{
    Path p;
    const auto c = r.getCentre();
    const float s = jmin (r.getWidth(), r.getHeight()) * 0.22f;
    if (pointsLeft)
    {
        p.startNewSubPath (c.x + s * 0.5f, c.y - s);
        p.lineTo (c.x - s * 0.5f, c.y);
        p.lineTo (c.x + s * 0.5f, c.y + s);
    }
    else
    {
        p.startNewSubPath (c.x - s * 0.5f, c.y - s);
        p.lineTo (c.x + s * 0.5f, c.y);
        p.lineTo (c.x - s * 0.5f, c.y + s);
    }
    return p;
}

//==============================================================================
PitchpanLookAndFeel::PitchpanLookAndFeel()
{
    setColour (ResizableWindow::backgroundColourId, Theme::body);

    setColour (Slider::textBoxTextColourId, Theme::text);
    setColour (Slider::textBoxOutlineColourId, Theme::body.withAlpha (0.0f));
    setColour (Slider::textBoxBackgroundColourId, Theme::body.withAlpha (0.0f));
    setColour (Slider::textBoxHighlightColourId, Theme::accent.withAlpha (0.4f));
    setColour (Slider::rotarySliderFillColourId, Theme::accent);

    setColour (ComboBox::backgroundColourId, Theme::well);
    setColour (ComboBox::textColourId, Theme::text);
    setColour (ComboBox::outlineColourId, Theme::controlBorder);
    setColour (ComboBox::arrowColourId, Theme::textMuted);

    setColour (PopupMenu::backgroundColourId, Theme::module);
    setColour (PopupMenu::textColourId, Theme::text);
    setColour (PopupMenu::highlightedBackgroundColourId, Theme::accentDim);
    setColour (PopupMenu::highlightedTextColourId, Theme::accentText);

    setColour (AlertWindow::backgroundColourId, Theme::module);
    setColour (AlertWindow::textColourId, Theme::text);
    setColour (AlertWindow::outlineColourId, Theme::moduleBorder);
    setColour (TextEditor::backgroundColourId, Theme::well);
    setColour (TextEditor::textColourId, Theme::text);
    setColour (TextEditor::outlineColourId, Theme::controlBorder);
    setColour (TextEditor::focusedOutlineColourId, Theme::accent);
    setColour (TextButton::buttonColourId, Theme::control);
    setColour (TextButton::textColourOffId, Theme::buttonText);
    setColour (TextButton::textColourOnId, Theme::accentText);

    setColour (TooltipWindow::backgroundColourId, Theme::module);
    setColour (TooltipWindow::textColourId, Theme::text);
    setColour (TooltipWindow::outlineColourId, Theme::moduleBorder);
}

void PitchpanLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                            float startAngle, float endAngle, Slider& slider)
{
    const auto bounds = Rectangle<int> (x, y, w, h).toFloat();
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 3.0f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const PathStrokeType stroke (4.0f, PathStrokeType::curved, PathStrokeType::rounded);

    Path trackArc;
    trackArc.addCentredArc (c.x, c.y, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour (Theme::track);
    g.strokePath (trackArc, stroke);

    if (pos > 0.001f)
    {
        Path valueArc;
        valueArc.addCentredArc (c.x, c.y, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour (slider.findColour (Slider::rotarySliderFillColourId));
        g.strokePath (valueArc, stroke);
    }

    const float bodyR = radius * 0.73f;
    g.setColour (Theme::knobBody);
    g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (Theme::knobRim);
    g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

    const float len = radius * 0.58f;
    g.setColour (Theme::text);
    g.drawLine (c.x, c.y, c.x + len * std::sin (angle), c.y - len * std::cos (angle), 2.5f);
}

Label* PitchpanLookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (Fonts::mono (12.5f));
    l->setJustificationType (Justification::centred);
    return l;
}

void PitchpanLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();

    g.setColour (on ? Theme::accentDim : (highlighted ? Theme::control.brighter (0.06f) : Theme::control));
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (on ? Theme::accent : Theme::controlBorder);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);

    g.setFont (Fonts::ui (13.0f));
    const auto textW = GlyphArrangement::getStringWidth (g.getCurrentFont(), b.getButtonText());
    const float total = 7.0f + 7.0f + textW;
    const float sx = r.getCentreX() - total * 0.5f;

    g.setColour (on ? Theme::accent : Theme::controlBorder);
    g.fillEllipse (sx, r.getCentreY() - 3.5f, 7.0f, 7.0f);

    g.setColour (on ? Theme::accentText : Theme::buttonText);
    g.drawText (b.getButtonText(), Rectangle<float> (sx + 14.0f, r.getY(), textW + 4.0f, r.getHeight()),
                Justification::centredLeft, false);
}

void PitchpanLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    const auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (Theme::well);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (box.hasKeyboardFocus (false) ? Theme::accent : Theme::controlBorder);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    Path arrow;
    const float ax = (float) w - 12.0f, ay = (float) h * 0.5f;
    arrow.startNewSubPath (ax - 3.5f, ay - 1.5f);
    arrow.lineTo (ax, ay + 2.0f);
    arrow.lineTo (ax + 3.5f, ay - 1.5f);
    g.setColour (Theme::textMuted);
    g.strokePath (arrow, PathStrokeType (1.4f, PathStrokeType::curved, PathStrokeType::rounded));
}

Font PitchpanLookAndFeel::getComboBoxFont (ComboBox&)      { return Fonts::mono (12.0f); }
Font PitchpanLookAndFeel::getPopupMenuFont()               { return Fonts::ui (14.0f); }

void PitchpanLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (4, 0, box.getWidth() - 20, box.getHeight());
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (Justification::centredLeft);
}

void PitchpanLookAndFeel::drawCallOutBoxBackground (CallOutBox&, Graphics& g, const Path& path, Image&)
{
    g.setColour (Theme::module);
    g.fillPath (path);
    g.setColour (Theme::controlBorder);
    g.strokePath (path, PathStrokeType (1.0f));
}

//==============================================================================
IconButton::IconButton (Icon i, const String& tooltipText, bool isFramed)
    : Button (tooltipText), icon (i), framed (isFramed)
{
    setTooltip (tooltipText);
    setMouseCursor (MouseCursor::PointingHandCursor);
}

void IconButton::paintButton (Graphics& g, bool highlighted, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool powerOn = icon == Icon::power && ! getToggleState(); // toggle state = bypassed

    if (framed)
    {
        g.setColour (highlighted ? Theme::control : Theme::module);
        g.fillRoundedRectangle (r, 7.0f);
        g.setColour (powerOn ? Theme::accent : Theme::moduleBorder);
        g.drawRoundedRectangle (r, 7.0f, 1.0f);
    }

    Colour ink = highlighted ? Theme::text : (framed ? Theme::buttonText : Theme::textMuted);
    if (icon == Icon::power)
        ink = powerOn ? Theme::accent : Theme::textMuted;
    if (down)
        ink = ink.darker (0.2f);

    g.setColour (ink);
    const PathStrokeType stroke (1.6f, PathStrokeType::curved, PathStrokeType::rounded);
    const auto c = r.getCentre();
    const float s = jmin (r.getWidth(), r.getHeight());

    switch (icon)
    {
        case Icon::left:  g.strokePath (chevron (r, true), stroke);  break;
        case Icon::right: g.strokePath (chevron (r, false), stroke); break;

        case Icon::save:
        {
            const auto b = Rectangle<float> (s * 0.42f, s * 0.42f).withCentre (c);
            Path p;
            p.startNewSubPath (b.getX(), b.getY());
            p.lineTo (b.getRight() - b.getWidth() * 0.25f, b.getY());
            p.lineTo (b.getRight(), b.getY() + b.getHeight() * 0.25f);
            p.lineTo (b.getRight(), b.getBottom());
            p.lineTo (b.getX(), b.getBottom());
            p.closeSubPath();
            p.addRectangle (b.getX() + b.getWidth() * 0.25f, b.getY(), b.getWidth() * 0.4f, b.getHeight() * 0.28f);
            p.addEllipse (Rectangle<float> (b.getWidth() * 0.28f, b.getWidth() * 0.28f).withCentre ({ c.x, b.getY() + b.getHeight() * 0.65f }));
            g.strokePath (p, PathStrokeType (1.4f, PathStrokeType::curved, PathStrokeType::rounded));
            break;
        }

        case Icon::gear:
        {
            const float outer = s * 0.24f, inner = s * 0.17f;
            Path p;
            for (int i = 0; i < 16; ++i)
            {
                const float a = MathConstants<float>::twoPi * (float) i / 16.0f;
                const float rad = (i % 2 == 0) ? outer : inner;
                const auto pt = c.getPointOnCircumference (rad, a);
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            p.closeSubPath();
            p.addEllipse (Rectangle<float> (s * 0.14f, s * 0.14f).withCentre (c));
            g.strokePath (p, PathStrokeType (1.4f, PathStrokeType::curved, PathStrokeType::rounded));
            break;
        }

        case Icon::power:
        {
            const float rad = s * 0.2f;
            Path p;
            p.addCentredArc (c.x, c.y, rad, rad, 0.0f, 0.65f, MathConstants<float>::twoPi - 0.65f, true);
            p.startNewSubPath (c.x, c.y - rad * 1.25f);
            p.lineTo (c.x, c.y - rad * 0.2f);
            g.strokePath (p, stroke);
            break;
        }
    }
}

//==============================================================================
void NoteDisplay::setState (int n, float f, float c, bool t)
{
    if (n == note && std::abs (f - hz) < 0.05f && std::abs (c - cents) < 0.5f && t == tracking)
        return;
    note = n; hz = f; cents = c; tracking = t;
    repaint();
}

void NoteDisplay::paint (Graphics& g)
{
    drawModule (g, getLocalBounds().toFloat());
    auto r = getLocalBounds().reduced (10);

    auto top = r.removeFromTop (16);
    drawCapsLabel (g, "Note", top, Justification::centredLeft);
    g.setColour (tracking ? Theme::accent : Theme::controlBorder);
    g.fillEllipse ((float) top.getRight() - 7.0f, (float) top.getCentreY() - 3.5f, 7.0f, 7.0f);

    g.setColour (note >= 0 ? Theme::text : Theme::textDim);
    g.setFont (Fonts::mono (34.0f, true));
    g.drawText (pp::noteName (note), r.removeFromTop (46), Justification::centred, false);

    g.setColour (Theme::textMuted);
    g.setFont (Fonts::mono (11.5f));
    g.drawText (note >= 0 ? String (hz, 1) + " Hz" : String ("-- Hz"), r.removeFromTop (16), Justification::centred, false);

    r.removeFromTop (8);
    auto bar = r.removeFromTop (6).toFloat();
    g.setColour (Theme::well);
    g.fillRoundedRectangle (bar, 3.0f);
    g.setColour (Theme::controlBorder);
    g.fillRect (bar.getCentreX() - 0.5f, bar.getY() - 2.0f, 1.0f, bar.getHeight() + 4.0f);
    if (note >= 0)
    {
        const float x = bar.getCentreX() + jlimit (-50.0f, 50.0f, cents) / 50.0f * bar.getWidth() * 0.5f;
        g.setColour (Theme::amber);
        g.fillRoundedRectangle (x - 2.0f, bar.getY(), 4.0f, bar.getHeight(), 2.0f);
    }

    r.removeFromTop (3);
    g.setColour (Theme::textMuted);
    g.setFont (Fonts::mono (11.0f));
    const int ct = roundToInt (cents);
    g.drawText (note >= 0 ? (ct > 0 ? "+" : "") + String (ct) + " ct" : String ("-- ct"),
                r.removeFromTop (14), Justification::centred, false);
}

//==============================================================================
PanHistory::PanHistory() : history (140, 0.0f) {}

void PanHistory::push (float pan, float w, bool byp)
{
    head = (head + 1) % (int) history.size();
    history[(size_t) head] = pan;
    current = pan;
    width = w;
    bypassed = byp;
    repaint();
}

void PanHistory::paint (Graphics& g)
{
    drawModule (g, getLocalBounds().toFloat());
    auto r = getLocalBounds().reduced (8);
    auto labels = r.removeFromBottom (16);
    r.removeFromBottom (4);
    const auto d = r.toFloat();

    g.setColour (Theme::display);
    g.fillRoundedRectangle (d, 6.0f);

    {
        Graphics::ScopedSaveState ss (g);
        Path clip;
        clip.addRoundedRectangle (d, 6.0f);
        g.reduceClipRegion (clip);

        g.setColour (Theme::accent.withAlpha (0.06f));
        g.fillRect (Rectangle<float> (d.getWidth() * width, d.getHeight()).withCentre (d.getCentre()));

        g.setColour (Colour (0xff2a2c32));
        for (float f : { 0.25f, 0.5f, 0.75f })
            g.fillRect (d.getX() + d.getWidth() * f - 0.5f, d.getY(), 1.0f, d.getHeight());

        const int n = (int) history.size();
        const float rowH = d.getHeight() / (float) n;
        auto xFor = [&] (float p) { return d.getCentreX() + p * d.getWidth() * 0.5f; };

        for (int i = 1; i < n; ++i)
        {
            const float a = history[(size_t) ((head - i + 1 + n) % n)];
            const float b = history[(size_t) ((head - i + n) % n)];
            const float alpha = (1.0f - (float) i / (float) n) * 0.9f;
            g.setColour ((bypassed ? Theme::textDim : Theme::accent).withAlpha (alpha));
            g.drawLine (xFor (a), d.getY() + (float) (i - 1) * rowH, xFor (b), d.getY() + (float) i * rowH, 2.0f);
        }

        g.setColour (bypassed ? Theme::textDim : Theme::accent);
        g.fillEllipse (xFor (current) - 5.0f, d.getY() + 1.0f, 10.0f, 10.0f);

        // current pan value, top-right corner of the display
        const int pct = roundToInt (std::abs (current) * 100.0f);
        const auto valueBox = d.toNearestInt().removeFromTop (24).removeFromRight (58).reduced (6, 4);
        g.setColour (Theme::well);
        g.fillRoundedRectangle (valueBox.toFloat(), 4.0f);
        g.setColour (bypassed ? Theme::textDim : Theme::accentText);
        g.setFont (Fonts::mono (12.5f, true));
        g.drawText (pct == 0 ? String ("C") : (current < 0 ? "L" : "R") + String (pct),
                    valueBox, Justification::centred, false);
    }

    // scale labels
    g.setFont (Fonts::mono (11.0f));
    g.setColour (Theme::textDim);
    const char* marks[] = { "L100", "L50", "C", "R50", "R100" };
    for (int i = 0; i < 5; ++i)
    {
        const int x = labels.getX() + roundToInt ((float) labels.getWidth() * (float) i * 0.25f);
        auto box = Rectangle<int> (60, labels.getHeight()).withCentre ({ x, labels.getCentreY() });
        auto just = Justification::centred;
        if (i == 0) { box.setX (labels.getX()); just = Justification::centredLeft; }
        if (i == 4) { box.setX (labels.getRight() - 60); just = Justification::centredRight; }
        g.drawText (marks[i], box, just, false);
    }
}

//==============================================================================
void InputMeter::setLevels (float levelDb, float gateDb)
{
    // simple release ballistics
    level = levelDb > level ? levelDb : jmax (levelDb, level - 1.5f);
    gate = gateDb;
    repaint();
}

void InputMeter::paint (Graphics& g)
{
    drawModule (g, getLocalBounds().toFloat());
    auto r = getLocalBounds().reduced (6, 8);
    drawCapsLabel (g, "In", r.removeFromTop (14));
    auto valueArea = r.removeFromBottom (14);
    r.removeFromTop (4);
    r.removeFromBottom (4);

    const auto bar = r.withSizeKeepingCentre (12, r.getHeight()).toFloat();
    g.setColour (Theme::well);
    g.fillRoundedRectangle (bar, 3.0f);

    auto toY = [&] (float db) { return bar.getBottom() - jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f) * bar.getHeight(); };

    const float top = toY (level);
    g.setColour (level > gate ? Theme::accent : Theme::accent.withAlpha (0.35f));
    g.fillRoundedRectangle (bar.withTop (top), 3.0f);

    g.setColour (Theme::amber);
    g.fillRect (bar.getX() - 2.0f, toY (gate) - 1.0f, bar.getWidth() + 4.0f, 2.0f);

    g.setColour (Theme::textMuted);
    g.setFont (Fonts::mono (10.5f));
    g.drawText (level <= -100.0f ? String ("-inf") : String (roundToInt (level)), valueArea, Justification::centred, false);
}

//==============================================================================
ModuleKnob::ModuleKnob (AudioProcessorValueTreeState& state, const String& paramID,
                        const String& t, Colour arcColour)
    : title (t),
      attachment (state, paramID, slider)
{
    slider.setSliderStyle (Slider::RotaryVerticalDrag);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 18);
    slider.setColour (Slider::rotarySliderFillColourId, arcColour);
    slider.setMouseDragSensitivity (180);
    slider.setVelocityBasedMode (false);
    slider.setScrollWheelEnabled (true);

    if (auto* p = state.getParameter (paramID))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));

    slider.setMouseCursor (MouseCursor::UpDownResizeCursor);
    addAndMakeVisible (slider);
}

void ModuleKnob::paint (Graphics& g)
{
    drawModule (g, getLocalBounds().toFloat());
    drawCapsLabel (g, title, getLocalBounds().reduced (6, 8).removeFromTop (14));
}

void ModuleKnob::resized()
{
    auto r = getLocalBounds().reduced (4, 6);
    r.removeFromTop (18);
    slider.setBounds (r);
}

//==============================================================================
static constexpr int whiteKeyW = 36, whiteKeyH = 78, blackKeyW = 22, blackKeyH = 48;

NotePicker::NotePicker (int initialNote, std::function<void (int)> cb)
    : note (initialNote), onPick (std::move (cb))
{
    setSize (500, 124);
}

Rectangle<int> NotePicker::keyboardArea() const
{
    return { 0, 22, whiteKeyW * 7, whiteKeyH };
}

Rectangle<int> NotePicker::octaveButton (int index) const
{
    const int x0 = keyboardArea().getRight() + 18;
    const int w = (getWidth() - x0 - 4 * 5) / 5;
    return { x0 + (index % 5) * (w + 5), 40 + (index / 5) * 32, w, 27 };
}

Path NotePicker::keyShape (int pc) const
{
    static const int whiteIndex[] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
    static const int blackAfter[] = { -1, 0, -1, 1, -1, -1, 3, -1, 4, -1, 5, -1 };
    const auto kb = keyboardArea();
    Path p;
    if (whiteIndex[pc] >= 0)
        p.addRoundedRectangle ((float) (kb.getX() + whiteIndex[pc] * whiteKeyW), (float) kb.getY(),
                               (float) whiteKeyW - 1.0f, (float) whiteKeyH, 4.0f, 4.0f, false, false, true, true);
    else
        p.addRoundedRectangle ((float) (kb.getX() + (blackAfter[pc] + 1) * whiteKeyW - blackKeyW / 2), (float) kb.getY(),
                               (float) blackKeyW, (float) blackKeyH, 3.0f, 3.0f, false, false, true, true);
    return p;
}

void NotePicker::paint (Graphics& g)
{
    drawCapsLabel (g, "Select center note", { 0, 0, 250, 14 }, Justification::centredLeft);
    drawCapsLabel (g, "Octave", { octaveButton (0).getX(), 22, 100, 14 }, Justification::centredLeft);

    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int pc = note % 12;

    for (int pass = 0; pass < 2; ++pass)          // whites first, then blacks on top
        for (int k = 0; k < 12; ++k)
        {
            const bool black = std::string (names[k]).size() == 2;
            if (black != (pass == 1)) continue;
            const auto shape = keyShape (k);
            g.setColour (k == pc ? Theme::accent : (black ? Theme::well : Theme::text));
            g.fillPath (shape);
            if (black)
            {
                g.setColour (Theme::controlBorder);
                g.strokePath (shape, PathStrokeType (1.0f));
            }
            else
            {
                g.setColour (Theme::knobBody);
                g.setFont (Fonts::ui (11.0f));
                g.drawText (names[k], shape.getBounds().removeFromBottom (18.0f), Justification::centred, false);
            }
        }

    const int octave = note / 12 - 2;
    for (int i = 0; i < 10; ++i)
    {
        const auto b = octaveButton (i).toFloat();
        const bool on = (i - 2) == octave;
        g.setColour (on ? Theme::accent : Theme::control);
        g.fillRoundedRectangle (b, 6.0f);
        g.setColour (on ? Theme::accent : Theme::controlBorder);
        g.drawRoundedRectangle (b.reduced (0.5f), 6.0f, 1.0f);
        g.setColour (on ? Theme::accentDark : Theme::buttonText);
        g.setFont (Fonts::mono (12.5f));
        g.drawText (String (i - 2), b, Justification::centred, false);
    }
}

void NotePicker::mouseUp (const MouseEvent& e)
{
    const auto pos = e.position;
    int newNote = -1;

    // black keys sit on top, so test them first
    for (int pass = 0; pass < 2 && newNote < 0; ++pass)
        for (int k = 0; k < 12; ++k)
        {
            const bool black = (k == 1 || k == 3 || k == 6 || k == 8 || k == 10);
            if (black != (pass == 0)) continue;
            if (keyShape (k).contains (pos))
            {
                newNote = (note / 12) * 12 + k;
                break;
            }
        }

    for (int i = 0; i < 10 && newNote < 0; ++i)
        if (octaveButton (i).contains (pos.toInt()))
            newNote = i * 12 + note % 12;

    if (newNote >= 0)
    {
        note = jlimit (0, 127, newNote);
        if (onPick) onPick (note);
        repaint();
    }
}

//==============================================================================
CenterNoteControl::CenterNoteControl (RangedAudioParameter& param)
    : attachment (param, [this] (float v) { note = roundToInt (v); noteButton.noteText = pp::noteName (note); noteButton.repaint(); })
{
    addAndMakeVisible (down);
    addAndMakeVisible (up);
    addAndMakeVisible (noteButton);
    noteButton.setTooltip ("Click to choose the center note");
    noteButton.setMouseCursor (MouseCursor::PointingHandCursor);

    down.onClick = [this] { setNote (note - 1); };
    up.onClick   = [this] { setNote (note + 1); };
    noteButton.onClick = [this] { openPicker(); };

    attachment.sendInitialUpdate();
}

void CenterNoteControl::setNote (int n)
{
    attachment.setValueAsCompleteGesture ((float) jlimit (0, 127, n));
}

void CenterNoteControl::openPicker()
{
    auto picker = std::make_unique<NotePicker> (note, [this] (int n) { setNote (n); });
    auto* editor = getTopLevelComponent();
    CallOutBox::launchAsynchronously (std::move (picker),
                                      editor->getLocalArea (this, noteButton.getBounds()),
                                      editor);
}

void CenterNoteControl::paint (Graphics& g)
{
    drawModule (g, getLocalBounds().toFloat());
    drawCapsLabel (g, "Center", getLocalBounds().reduced (6, 8).removeFromTop (14));
}

void CenterNoteControl::resized()
{
    auto r = getLocalBounds().reduced (4);
    auto row = r.withSizeKeepingCentre (r.getWidth(), 32).translated (0, 6);
    down.setBounds (row.removeFromLeft (22));
    up.setBounds (row.removeFromRight (22));
    noteButton.setBounds (row.reduced (2, 0));
}

void CenterNoteControl::NoteButton::paintButton (Graphics& g, bool highlighted, bool)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (Theme::well);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (highlighted ? Theme::accent : Theme::controlBorder);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
    g.setColour (Theme::text);
    g.setFont (Fonts::mono (17.0f, true));
    g.drawText (noteText, getLocalBounds(), Justification::centred, false);
}
