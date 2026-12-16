#include "PluginEditor.h"

//==============================================================================
// Look
TransmitterLook::TransmitterLook()
{
    setColour (juce::PopupMenu::backgroundColourId, Pal::body);
    setColour (juce::PopupMenu::textColourId, Pal::ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Pal::hot);
    setColour (juce::PopupMenu::highlightedTextColourId, Pal::screen);
    setColour (juce::PopupMenu::headerTextColourId, Pal::hot);
    setColour (juce::ComboBox::textColourId, Pal::ink);
    setColour (juce::ComboBox::arrowColourId, Pal::hot);
    setColour (juce::TextButton::textColourOffId, Pal::ink);
    setColour (juce::TextButton::textColourOnId, Pal::screen);
    setColour (juce::ToggleButton::textColourId, Pal::ink);
    setColour (juce::ListBox::backgroundColourId, Pal::screen);
    setColour (juce::AlertWindow::backgroundColourId, Pal::body);
    setColour (juce::AlertWindow::textColourId, Pal::ink);
    setColour (juce::TextEditor::backgroundColourId, Pal::screen);
    setColour (juce::TextEditor::textColourId, Pal::ink);
    setColour (juce::TextEditor::outlineColourId, Pal::edge);
    setColour (juce::TextEditor::focusedOutlineColourId, Pal::hot);
    setColour (juce::Label::textColourId, Pal::ink);
    setColour (juce::Slider::textBoxTextColourId, Pal::ink);
    setColour (juce::Slider::textBoxBackgroundColourId, Pal::screen);
    setColour (juce::Slider::textBoxOutlineColourId, Pal::edge);
    setColour (juce::TooltipWindow::backgroundColourId, Pal::button);
    setColour (juce::TooltipWindow::textColourId, Pal::ink);
    setColour (juce::TooltipWindow::outlineColourId, Pal::edge);
    setColour (juce::ScrollBar::thumbColourId, Pal::dim);
}

void TransmitterLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float full = (float) juce::jmin (w, h) * 0.5f - 1.0f, r = full - 9.0f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const float ang = a0 + pos * (a1 - a0);
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float zero = bipolar ? (float) s.valueToProportionOfLength (0.0) : 0.0f;
    const float lo = juce::jmin (zero, pos), hi = juce::jmax (zero, pos);

    // engraved ticks light up as far as the knob is turned
    for (int i = 0; i <= 20; ++i)
    {
        const float p = (float) i / 20.0f, a = a0 + p * (a1 - a0);
        const bool on = p >= lo - 0.001f && p <= hi + 0.001f;
        const float r0 = r + 4.0f, r1 = r + (i % 5 == 0 ? 9.0f : 6.5f);
        g.setColour (on ? Pal::hot : juce::Colour (0xff56625d));
        g.drawLine (cx + r0 * std::sin (a), cy - r0 * std::cos (a), cx + r1 * std::sin (a), cy - r1 * std::cos (a), on ? 1.4f : 1.0f);
    }
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4b5250), cx, cy - r, juce::Colour (0xff151817), cx, cy + r, false));
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (juce::Colour (0xff080a09));
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.2f);
    const float c = r * 0.68f;
    g.setColour (juce::Colour (0xff282c2b));
    g.fillEllipse (cx - c, cy - c, c * 2.0f, c * 2.0f);
    g.setColour (juce::Colour (0xff454c4a));
    g.drawEllipse (cx - c, cy - c, c * 2.0f, c * 2.0f, 0.7f);
    g.setColour (juce::Colour (0xffeef3ef));
    g.drawLine (cx + r * 0.35f * std::sin (ang), cy - r * 0.35f * std::cos (ang), cx + (r - 2.0f) * std::sin (ang), cy - (r - 2.0f) * std::cos (ang), 2.0f);
}

void TransmitterLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                        juce::Slider::SliderStyle, juce::Slider&)
{
    const float cx = (float) x + (float) w * 0.5f;
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = (float) y + (float) h * (float) i / 10.0f;
        g.setColour (ty >= pos ? Pal::hot : juce::Colour (0xff56625d));
        g.drawLine (cx + 13.0f, ty, cx + (i % 5 == 0 ? 21.0f : 18.0f), ty, 1.0f);
    }
    g.setColour (Pal::screen);
    g.fillRect (cx - 2.0f, (float) y, 4.0f, (float) h);
    const juce::Rectangle<float> t (cx - 11.0f, pos - 9.0f, 22.0f, 18.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4b5250), 0.0f, t.getY(), juce::Colour (0xff1a1d1c), 0.0f, t.getBottom(), false));
    g.fillRoundedRectangle (t, 2.0f);
    g.setColour (juce::Colour (0xff080a09));
    g.drawRoundedRectangle (t, 2.0f, 1.0f);
    g.setColour (juce::Colour (0xffeef3ef));
    g.drawLine (t.getX() + 3.0f, pos, t.getRight() - 3.0f, pos, 1.6f);
}

static void metalButton (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (c.brighter (0.25f));
    g.drawLine (r.getX() + 3.0f, r.getY() + 1.0f, r.getRight() - 3.0f, r.getY() + 1.0f, 1.0f);
    g.setColour (juce::Colour (0xff0c0e0d));
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
}

void TransmitterLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    metalButton (g, r, highlighted ? Pal::button.brighter (0.08f) : Pal::button);
    const bool on = b.getToggleState();
    g.setColour (on ? Pal::hot : Pal::screen);
    g.fillEllipse (r.getX() + 10.0f, r.getCentreY() - 3.5f, 7.0f, 7.0f);
    g.setColour (on ? Pal::ink : Pal::dim);
    g.setFont (uiFont (12.5f));
    g.drawFittedText (b.getButtonText(), r.withTrimmedLeft (24.0f).toNearestInt(), juce::Justification::centredLeft, 2);
}

void TransmitterLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down)
{
    auto c = b.getToggleState() ? Pal::hot : Pal::button;
    if (down) c = c.brighter (0.2f); else if (highlighted) c = c.brighter (0.08f);
    metalButton (g, b.getLocalBounds().toFloat().reduced (1.0f), c);
}

void TransmitterLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    metalButton (g, juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (1.0f), Pal::button);
    juce::Path arrow;
    const float ax = (float) w - 13.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (Pal::hot);
    g.fillPath (arrow);
}
//==============================================================================
// ParamControl
ParamControl::ParamControl (TransmitterProcessor& p, const juce::String& paramID, Kind k, const juce::String& cap)
    : id (paramID), kind (k), proc (p)
{
    prm = p.apvts.getParameter (paramID);
    jassert (prm != nullptr);
    caption = cap.isNotEmpty() ? cap : (prm != nullptr ? prm->getName (40) : paramID);

    switch (kind)
    {
        case Knob:
        case Fader:
            slider.setSliderStyle (kind == Knob ? juce::Slider::RotaryHorizontalVerticalDrag : juce::Slider::LinearVertical);
            slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            if (kind == Knob) slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
            addAndMakeVisible (slider);
            sa = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, paramID, slider);
            if (prm != nullptr) slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
            slider.addMouseListener (this, false);
            break;
        case Switch:
            toggle.setButtonText (caption);
            addAndMakeVisible (toggle);
            ba = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, paramID, toggle);
            toggle.addMouseListener (this, false);
            break;
        case Menu:
            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (prm)) combo.addItemList (c->choices, 1);
            addAndMakeVisible (combo);
            ca = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, paramID, combo);
            break;
        case Number:
            slider.setSliderStyle (juce::Slider::IncDecButtons);
            slider.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 52, 28);
            addAndMakeVisible (slider);
            sa = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, paramID, slider);
            break;
        case Pad:
        default:
            break;
    }
    startTimerHz (15);
}

ParamControl::~ParamControl()
{
    stopTimer();
    slider.removeMouseListener (this);
    toggle.removeMouseListener (this);
    if (padDown && prm != nullptr) { prm->setValueNotifyingHost (0.0f); prm->endChangeGesture(); }
}

void ParamControl::resized()
{
    auto r = getLocalBounds();
    switch (kind)
    {
        case Knob:   slider.setBounds (r.withTrimmedTop (16).withTrimmedBottom (16).reduced (6, 0)); break;
        case Fader:  slider.setBounds (r.withTrimmedTop (18).withTrimmedBottom (18).reduced (20, 4)); break;
        case Switch: toggle.setBounds (r.withSizeKeepingCentre (r.getWidth() - 4, 34)); break;
        case Menu:   combo.setBounds (r.withTrimmedTop (22).withHeight (28).reduced (4, 0)); break;
        case Number: slider.setBounds (r.withTrimmedTop (22).withHeight (28).reduced (2, 0)); break;
        case Pad: default: break;
    }
}

juce::String ParamControl::valueText() const
{
    if (prm == nullptr) return {};
    if (dynamic_cast<juce::AudioParameterFloat*> (prm) == nullptr) return prm->getCurrentValueAsText();
    const auto range = prm->getNormalisableRange();
    const float v = prm->convertFrom0to1 (prm->getValue());
    const auto unit = prm->getLabel();
    if (range.start == 0.0f && range.end == 1.0f) return juce::String (juce::roundToInt (v * 100.0f)) + "%";
    if (unit == "st") return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " st";
    if (unit == "Hz") return juce::String (juce::roundToInt (v)) + " Hz";
    if (unit == "ms") return juce::String (juce::roundToInt (v)) + " ms";
    if (unit == "s") return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, 2) + " s";
    if (unit == "dB") return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB";
    if (unit == "x") return juce::String (v, 2) + "x";
    return juce::String (v, 2);
}

void ParamControl::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    if (kind == Pad)
    {
        auto pr = r.toFloat().reduced (3.0f);
        const bool on = lit || padDown, boom = id == "end_explode";
        metalButton (g, pr, boom ? (on ? Pal::red.brighter (0.4f) : Pal::red) : (on ? Pal::hot : Pal::button));
        g.setColour (boom ? juce::Colour (0xfffff3ee) : (on ? Pal::screen : Pal::ink));
        g.setFont (uiFont (boom ? 14.5f : 13.0f));
        g.drawFittedText (caption, pr.toNearestInt().reduced (4), juce::Justification::centred, 2);
    }
    else if (kind != Switch)
    {
        g.setColour (Pal::ink.withAlpha (0.9f));
        g.setFont (uiFont (12.5f));
        g.drawFittedText (caption, r.removeFromTop (16), juce::Justification::centred, 1);
        if (kind != Menu && kind != Number)
        {
            g.setColour (Pal::dim);
            g.setFont (uiFont (11.0f));
            g.drawFittedText (valueText(), getLocalBounds().removeFromBottom (16), juce::Justification::centred, 1);
        }
    }
    if (mapped)
    {
        g.setColour (Pal::mid);
        g.fillEllipse ((float) getWidth() - 9.0f, 3.0f, 5.0f, 5.0f);
    }
}

void ParamControl::paintOverChildren (juce::Graphics& g)
{
    if (flash > 0.02f && (kind == Knob || kind == Fader))
    {
        g.setColour (Pal::hot.withAlpha (flash * 0.35f));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 8.0f, 1.5f);
    }
    if (learning)
    {
        const float pulse = 0.55f + 0.45f * std::sin ((float) juce::Time::getMillisecondCounter() * 0.008f);
        g.setColour (Pal::learn.withAlpha (pulse));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 8.0f, 2.0f);
        g.setFont (uiFont (10.0f, true));
        g.drawFittedText ("MOVE A CONTROL", getLocalBounds().removeFromBottom (14), juce::Justification::centred, 1);
    }
}

void ParamControl::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showLearnMenu(); return; }
    if (kind == Pad && e.eventComponent == this && prm != nullptr)
    {
        padDown = true;
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (1.0f);
        repaint();
    }
}

void ParamControl::mouseUp (const juce::MouseEvent& e)
{
    if (kind == Pad && padDown && e.eventComponent == this && prm != nullptr)
    {
        padDown = false;
        prm->setValueNotifyingHost (0.0f);
        prm->endChangeGesture();
        repaint();
    }
}

void ParamControl::showLearnMenu()
{
    const bool isBool = dynamic_cast<juce::AudioParameterBool*> (prm) != nullptr;
    const auto link = proc.bindingText (id);
    juce::PopupMenu m;
    m.addSectionHeader (caption);
    m.addItem (1, learning ? "Cancel MIDI Learn" : "MIDI Learn  (then move a KeyLab control)");
    m.addItem (2, link.isEmpty() ? "Forget MIDI  (not linked)" : "Forget MIDI  (" + link + ")", link.isNotEmpty());
    if (isBool)
    {
        const int mode = proc.bindingMode (id);
        m.addSeparator();
        m.addItem (3, "Button: Momentary (held = on)", link.isNotEmpty(), mode == 0);
        m.addItem (4, "Button: Toggle (press = on / off)", link.isNotEmpty(), mode == 1);
    }
    m.addSeparator();
    m.addItem (5, "Reset to default");

    juce::Component::SafePointer<ParamControl> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r)
    {
        if (safe == nullptr) return;
        auto& self = *safe;
        switch (r)
        {
            case 1: if (self.learning) self.proc.cancelLearn(); else self.proc.startLearn (self.id); break;
            case 2: self.proc.forget (self.id); break;
            case 3: self.proc.setBindingMode (self.id, 0); break;
            case 4: self.proc.setBindingMode (self.id, 1); break;
            case 5:
                if (self.prm != nullptr)
                {
                    self.prm->beginChangeGesture();
                    self.prm->setValueNotifyingHost (self.prm->getDefaultValue());
                    self.prm->endChangeGesture();
                }
                break;
            default: break;
        }
    });
}

void ParamControl::timerCallback()
{
    bool dirty = false;
    const bool l = proc.learningParam() == id;
    if (l != learning || l) { learning = l; dirty = true; }
    const int ver = proc.bindingsVersion();
    if (ver != lastVersion)
    {
        lastVersion = ver;
        const auto t = proc.bindingText (id);
        mapped = t.isNotEmpty();
        setTooltip (mapped ? caption + "  -  linked to " + t + "  (right click to change)" : caption + "  -  right click for MIDI Learn");
        dirty = true;
    }
    if (prm != nullptr)
    {
        const float v = prm->getValue();
        if (std::abs (v - lastVal) > 1.0e-4f)
        {
            if (lastVal >= 0.0f) flash = 1.0f;
            lastVal = v; dirty = true;
        }
        const bool nowLit = v > 0.5f;
        if (nowLit != lit) { lit = nowLit; dirty = true; }
    }
    if (flash > 0.0f) { flash *= 0.8f; if (flash < 0.02f) flash = 0.0f; dirty = true; }
    if (dirty) repaint();
}

//==============================================================================
// the screen
static bool stepIsChopped (int action) { return action != gz::ChaosEngine::Live; }

static const char* actionName (int a)
{
    static const char* names[] = { "clean", "repeat", "roll", "reverse", "pitch down", "pitch up", "tape stop", "tape start", "shuffle", "gate" };
    return names[juce::jlimit (0, 9, a)];
}

void SpectrumView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (14.0f, 10.0f);
    auto head = r.removeFromTop (20.0f);
    g.setFont (uiFont (12.5f));
    g.setColour (Pal::ink);
    g.drawText (juce::String ("Chaos: ") + actionName (proc.chaos.currentAction()), head, juce::Justification::centredLeft);
    g.setColour (Pal::dim);
    g.drawText (juce::String (proc.bpmShown.load(), 1) + " bpm    bar " + juce::String (juce::jmax (1, (int) proc.barShown.load()))
                + (proc.hostPlayingShown.load() ? "" : "    stopped"), head, juce::Justification::centredRight);
    auto foot = r.removeFromBottom (22.0f);
    r.removeFromTop (4.0f);

    constexpr int cols = TransmitterProcessor::gridCols, rowsN = TransmitterProcessor::gridRows;
    const float cw = r.getWidth() / (float) cols, ch = r.getHeight() / (float) rowsN;
    const int steps = juce::jmax (1, proc.chaos.uiSteps.load()), now = proc.gridCol.load();
    for (int c = 0; c < cols; ++c)
    {
        const bool hot = stepIsChopped (proc.chaos.uiActions[juce::jlimit (0, gz::ChaosEngine::maxUiSteps - 1, c * juce::jmin (steps, 16) / cols)].load());
        for (int k = 0; k < rowsN; ++k)
        {
            const float lvl = juce::jlimit (0.0f, 1.0f, (gz::gainToDb (proc.grid[(size_t) c][(size_t) k].load()) + 62.0f) / 50.0f);
            g.setColour ((hot ? Pal::hot : Pal::mid).withAlpha (0.07f + 0.93f * lvl * lvl));
            g.fillRect (r.getX() + (float) c * cw, r.getBottom() - (float) (k + 1) * ch, cw - 1.2f, ch - 1.2f);
        }
        if (c == now) { g.setColour (Pal::ink.withAlpha (0.5f)); g.fillRect (r.getX() + (float) c * cw, r.getY(), 1.2f, r.getHeight()); }
    }
    g.setFont (uiFont (11.5f));
    for (int i = 0; i <= 16; ++i)
    {
        const float x = foot.getX() + foot.getWidth() * (float) i / 16.0f;
        g.setColour (Pal::dim);
        g.drawLine (x, foot.getY() + 3.0f, x, foot.getY() + (i % 4 == 0 ? 10.0f : 6.0f), 1.0f);
        if (i % 4 == 0 && i < 16) g.drawText (juce::String (i / 4 + 1), juce::Rectangle<float> (x + 4.0f, foot.getY() + 6.0f, 20.0f, 14.0f), juce::Justification::centredLeft);
    }
}

const juce::StringArray& ChainView::names()
{
    static const juce::StringArray n { "Main", "Source", "Voice", "Vocoder", "Chaos", "Texture", "Space", "MIDI" };
    return n;
}

// how strongly a block is used
float ChainView::levelOf (int b) const
{
    auto v = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
    switch (b)
    {
        case 1: return juce::jlimit (0.0f, 1.0f, (gz::gainToDb (proc.meterIn.load()) + 60.0f) / 60.0f);
        case 2: return v ("demon_mix");
        case 3: return proc.keysHeld.load() > 0 ? v ("voc_mix") : 0.0f;
        case 4: return v ("chaos_amount");
        case 5: return juce::jmax (v ("cloud_mix"), v ("tape_wow"), juce::jmax (v ("tape_drive"), v ("lofi_crush"), v ("lofi_rate")));
        case 6: return juce::jmax (v ("dly_mix"), v ("rev_mix"));
        default: return 0.0f;
    }
}

void ChainView::paint (juce::Graphics& g)
{
    const int n = names().size();
    const float rh = (float) (getHeight() - 16) / (float) n;
    g.setColour (juce::Colour (0xff3b4e48));
    g.drawLine (24.0f, 8.0f + rh * 1.5f, 24.0f, 8.0f + rh * ((float) n - 1.5f), 1.2f);
    g.setFont (uiFont (14.0f));
    for (int i = 0; i < n; ++i)
    {
        const auto row = juce::Rectangle<float> (0.0f, 8.0f + rh * (float) i, (float) getWidth(), rh);
        const bool sel = i == selected, inChain = i > 0 && i < n - 1;
        if (sel) { g.setColour (juce::Colour (0xff14211d)); g.fillRect (row); }
        const float lvl = levelOf (i), cy = row.getCentreY();
        if (inChain)
        {
            g.setColour (sel ? Pal::hot : (lvl > 0.01f ? Pal::mid : Pal::screen));
            g.fillEllipse (20.0f, cy - 4.0f, 8.0f, 8.0f);
            g.setColour (sel ? Pal::hot : Pal::dim);
            g.drawEllipse (20.0f, cy - 4.0f, 8.0f, 8.0f, 1.1f);
            const float x0 = (float) getWidth() - 74.0f;
            g.setColour (Pal::line); g.fillRect (x0, cy - 1.0f, 58.0f, 2.0f);
            g.setColour (sel ? Pal::hot : Pal::dim); g.fillRect (x0, cy - 1.0f, 58.0f * juce::jlimit (0.0f, 1.0f, lvl), 2.0f);
        }
        g.setColour (sel ? Pal::hot : (inChain ? Pal::dim : Pal::ink));
        g.drawText (names()[i], row.withTrimmedLeft (40.0f), juce::Justification::centredLeft);
    }
}

void ChainView::mouseDown (const juce::MouseEvent& e)
{
    const int i = (int) ((float) (e.y - 8) / ((float) (getHeight() - 16) / (float) names().size()));
    if (onSelect && juce::isPositiveAndBelow (i, names().size())) onSelect (i);
}

//==============================================================================
// ending: linked tracks
static juce::String shownName (const std::shared_ptr<gz::LinkMember>& m)
{
    const auto s = juce::String::fromUTF8 (m->getName().c_str());
    return s.isNotEmpty() ? s : "Track " + juce::String (m->order.load());
}

void TrackList::paint (juce::Graphics& g)
{
    const auto tracks = proc.linkedTracks();
    g.setFont (uiFont (12.5f));
    g.setColour (tracks.size() > 1 ? Pal::hot : Pal::dim);
    g.drawText (tracks.size() > 1 ? juce::String ((int) tracks.size()) + " tracks linked" : juce::String ("Only this track so far"),
                juce::Rectangle<int> (14, 8, getWidth() - 20, 18), juce::Justification::centredLeft);
    const float rh = rowHeight ((int) tracks.size());
    float y = 30.0f;
    g.setFont (uiFont (juce::jlimit (9.0f, 13.0f, rh * 0.62f)));
    for (auto& m : tracks)
    {
        const juce::Rectangle<float> row (0.0f, y, (float) getWidth(), rh);
        const bool me = proc.isMe (m);
        if (me) { g.setColour (juce::Colour (0xff14211d)); g.fillRect (row); }
        const float lvl = juce::jlimit (0.0f, 1.0f, (gz::gainToDb (m->level.load()) + 60.0f) / 60.0f);
        g.setColour (Pal::line.interpolatedWith (Pal::hot, lvl));
        g.fillEllipse (14.0f, row.getCentreY() - 3.5f, 7.0f, 7.0f);
        g.setColour (me ? Pal::hot : Pal::ink);
        g.drawText (shownName (m), row.withTrimmedLeft (28.0f).withWidth ((float) getWidth() * 0.46f - 28.0f), juce::Justification::centredLeft);
        g.setColour (Pal::dim);
        g.drawText (TransmitterProcessor::roleNames()[m->role.load()], row.withTrimmedLeft ((float) getWidth() * 0.48f), juce::Justification::centredLeft);
        y += rh;
    }
}

void TrackList::mouseDown (const juce::MouseEvent& e)
{
    const auto tracks = proc.linkedTracks();
    const int i = (int) (((float) e.y - 30.0f) / rowHeight ((int) tracks.size()));
    if (e.y < 30 || ! juce::isPositiveAndBelow (i, (int) tracks.size())) return;
    const auto m = tracks[(size_t) i];
    juce::PopupMenu menu;
    menu.addSectionHeader (shownName (m));
    const auto& roles = TransmitterProcessor::roleNames();
    for (int k = 0; k < roles.size(); ++k) menu.addItem (k + 1, roles[k], true, m->role.load() == k);
    menu.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [m] (int r) { if (r > 0) m->askRole = r - 1; });
}

//==============================================================================
// ending: timeline
void EndingView::paint (juce::Graphics& g)
{
    auto v = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
    auto text = [this] (const char* id) { return proc.apvts.getParameter (id)->getCurrentValueAsText(); };
    static const int bars5[5] = { 1, 2, 4, 8, 16 };
    const int build = bars5[juce::jlimit (0, 3, (int) v ("end_build"))], len = bars5[juce::jlimit (0, 4, (int) v ("end_len"))];
    const int live = proc.liveBarShown(), bar = live > 0 ? live : (int) v ("end_bar");
    const bool on = v ("end_on") > 0.5f || live > 0;
    const int phase = proc.ending.phase();

    auto r = getLocalBounds().toFloat().reduced (14.0f, 10.0f);
    auto head = r.removeFromTop (20.0f), foot = r.removeFromBottom (20.0f);
    g.setFont (uiFont (12.5f));
    g.setColour (on ? Pal::ink : Pal::dim);
    static const char* phases[] = { "waiting", "building up", "exploding", "over" };
    g.drawText (! on ? juce::String ("Ending is off") : "Explodes at bar " + juce::String (bar) + (live > 0 ? " (live)" : "") + "  -  " + phases[juce::jlimit (0, 3, phase)],
                head, juce::Justification::centredLeft);
    g.setColour (Pal::dim);
    g.drawText ("now at bar " + juce::String (juce::jmax (1, (int) proc.barShown.load())), head, juce::Justification::centredRight);

    const float total = (float) (build + len) * 1.08f, bw = r.getWidth() / total, xE = r.getX() + bw * (float) build, xX = xE + bw * (float) len;
    const float cy = r.getCentreY(), hh = r.getHeight() * 0.42f;
    const float alpha = on ? 1.0f : 0.35f;
    juce::Random rnd ((int) v ("end_variation") * 7919 + 5);
    // build: steady, then shorter and shorter cuts
    for (float x = r.getX(); x < xE - 2.0f;)
    {
        const float t = (x - r.getX()) / juce::jmax (1.0f, xE - r.getX()), w = juce::jmax (2.0f, (1.0f - t) * 9.0f);
        const float h = hh * (0.25f + 0.45f * t) * (0.55f + 0.45f * rnd.nextFloat());
        g.setColour (Pal::mid.interpolatedWith (Pal::hot, t * t).withAlpha (alpha));
        g.fillRect (x, cy - h, w * 0.75f, h * 2.0f);
        x += w;
    }
    const int pieces = 40 + (int) (v ("end_density") * 130.0f);
    for (int i = 0; i < pieces; ++i)
    {
        const float t = std::pow (rnd.nextFloat(), 1.3f), y = (rnd.nextFloat() - 0.5f) * 2.0f * hh * (0.3f + 0.75f * t);
        const float w = 2.0f + rnd.nextFloat() * 12.0f * (1.0f - t * 0.5f), h = 2.0f + rnd.nextFloat() * hh * 0.45f * (1.0f - t * 0.75f);
        g.setColour (Pal::hot.withAlpha (alpha * (1.0f - 0.8f * t)));
        g.fillRect (xE + 3.0f + t * (xX - xE - 14.0f), cy + y - h * 0.5f, w, h);
    }
    g.setColour (Pal::line.brighter (0.4f)); g.drawLine (xX, cy, r.getRight(), cy, 1.2f);
    g.setColour (Pal::red.withAlpha (alpha)); g.fillRect (xE, r.getY(), 1.6f, r.getHeight());
    if (phase == 1 || phase == 2)
    {
        const float x = phase == 1 ? r.getX() + (xE - r.getX()) * proc.ending.progress() : xE + (xX - xE) * proc.ending.progress();
        g.setColour (juce::Colours::white); g.fillRect (x, r.getY(), 1.6f, r.getHeight());
    }
    g.setColour (Pal::dim);
    g.drawText ("Build  " + text ("end_build"), foot.withWidth (juce::jmax (90.0f, xE - r.getX())), juce::Justification::centredLeft);
    g.drawText ("Bar " + juce::String (bar) + "   Explosion  " + text ("end_len"), foot.withTrimmedLeft (juce::jmax (94.0f, xE - r.getX() + 4.0f)), juce::Justification::centredLeft);
    g.drawText (text ("end_finish"), foot, juce::Justification::centredRight);
}
//==============================================================================
// SampleView
SampleView::SampleView (TransmitterProcessor& p) : proc (p)
{
    addAndMakeVisible (loadBtn);
    addAndMakeVisible (clearBtn);
    loadBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Load a sample or recording",
                                                       juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                       "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (f.existsAsFile()) proc.loadSample (f);
                              });
    };
    clearBtn.onClick = [this] { proc.clearSample(); };
    startTimerHz (20);
}

void SampleView::resized()
{
    auto r = getLocalBounds().reduced (12, 10);
    auto top = r.removeFromTop (26);
    clearBtn.setBounds (top.removeFromRight (80));
    top.removeFromRight (8);
    loadBtn.setBounds (top.removeFromRight (110));
}

void SampleView::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false;
    if (files.size() > 0) proc.loadSample (juce::File (files[0]));
    repaint();
}

void SampleView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (dragOver ? Pal::button : Pal::screen);
    g.fillRoundedRectangle (r, 10.0f);
    if (dragOver) { g.setColour (Pal::hot); g.drawRoundedRectangle (r.reduced (1.0f), 10.0f, 2.0f); }
    auto in = r.reduced (12.0f, 10.0f);
    auto top = in.removeFromTop (26.0f);
    g.setFont (uiFont (12.0f, true));
    g.setColour (Pal::hot);
    const auto name = proc.getSampleName();
    g.drawText (name.isEmpty() ? "SAMPLE  -  drop an audio file here (wav, aiff, flac, mp3, ogg)" : "SAMPLE  -  " + name, top, juce::Justification::centredLeft);
    in.removeFromTop (6.0f);

    const auto peaks = proc.getSamplePeaks();
    g.setColour (Pal::screen);
    g.fillRoundedRectangle (in, 6.0f);
    if (peaks.empty()) return;
    const float bw = in.getWidth() / (float) peaks.size();
    g.setColour (Pal::hot.withAlpha (0.75f));
    for (size_t i = 0; i < peaks.size(); ++i)
    {
        const float hgt = juce::jlimit (0.0f, 1.0f, peaks[i] * 1.8f) * in.getHeight() * 0.48f;
        g.fillRect (in.getX() + (float) i * bw, in.getCentreY() - hgt, juce::jmax (1.0f, bw - 0.5f), hgt * 2.0f);
    }
    const float prog = proc.sampleProgress();
    if (prog >= 0.0f)
    {
        g.setColour (Pal::ink);
        const float x = in.getX() + in.getWidth() * juce::jlimit (0.0f, 1.0f, prog);
        g.drawLine (x, in.getY(), x, in.getBottom(), 1.5f);
    }
}

//==============================================================================
// MidiPage
MidiPage::MidiPage (TransmitterProcessor& p) : proc (p)
{
    for (auto* b : { &quickBtn, &skipBtn, &stopBtn, &defaultsBtn, &clearBtn, &removeBtn, &folderBtn }) addAndMakeVisible (*b);
    quickBtn.onClick = [this] { proc.startQuickLearn(); };
    skipBtn.onClick = [this] { proc.skipQuickLearn(); };
    stopBtn.onClick = [this] { proc.stopQuickLearn(); };
    defaultsBtn.onClick = [this] { proc.resetKeyLabDefaults(); };
    clearBtn.onClick = [this] { proc.clearAllBindings(); };
    removeBtn.onClick = [this] { proc.removeBinding (list.getSelectedRow()); };
    folderBtn.onClick = [] { TransmitterProcessor::dataFolder().createDirectory(); TransmitterProcessor::dataFolder().startAsProcess(); };
    list.setModel (this);
    list.setRowHeight (24);
    addAndMakeVisible (list);
    startTimerHz (10);
}

void MidiPage::resized()
{
    auto r = getLocalBounds().reduced (14, 12);
    r.removeFromTop (74);
    auto row = r.removeFromTop (32);
    for (auto* b : { &quickBtn, &skipBtn, &stopBtn })
    {
        b->setBounds (row.removeFromLeft (b == &quickBtn ? 170 : 70));
        row.removeFromLeft (8);
    }
    for (auto* b : { &folderBtn, &clearBtn, &defaultsBtn, &removeBtn })
    {
        b->setBounds (row.removeFromRight (b == &defaultsBtn || b == &removeBtn ? 140 : 100));
        row.removeFromRight (8);
    }
    r.removeFromTop (10);
    list.setBounds (r);
}

void MidiPage::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Pal::screen);
    g.fillRoundedRectangle (r, 10.0f);
    auto in = getLocalBounds().reduced (14, 12);
    auto head = in.removeFromTop (70);
    g.setColour (proc.learningParam().isNotEmpty() ? Pal::learn : Pal::hot);
    g.setFont (uiFont (17.0f, true));
    g.drawText (promptText, head.removeFromTop (30), juce::Justification::centredLeft);
    g.setColour (Pal::dim);
    g.setFont (uiFont (12.0f));
    g.drawFittedText ("Right click any knob, fader, switch or pad -> MIDI Learn -> move the KeyLab control. "
                      "Links are saved in Documents\\Glizzarine Transmitter 2\\MidiMap.xml and load in every project automatically. "
                      "Buttons and pads can be momentary (held) or toggle (right click).",
                      head, juce::Justification::topLeft, 3);
}

void MidiPage::timerCallback()
{
    juce::String t;
    if (proc.quickLearnActive()) t = proc.quickLearnPrompt();
    else if (proc.learningParam().isNotEmpty())
    {
        auto* prm = proc.apvts.getParameter (proc.learningParam());
        t = "Waiting for MIDI: move a control for " + (prm != nullptr ? prm->getName (40) : proc.learningParam());
    }
    else t = "MIDI LINKS  (" + juce::String (proc.getBindings().size()) + ")";
    if (t != promptText) { promptText = t; repaint(); }
    if (proc.bindingsVersion() != lastVersion) { lastVersion = proc.bindingsVersion(); list.updateContent(); list.repaint(); }
}

int MidiPage::getNumRows() { return proc.getBindings().size(); }

void MidiPage::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    const auto& bs = proc.getBindings();
    if (! juce::isPositiveAndBelow (row, bs.size())) return;
    const auto& b = bs.getReference (row);
    if (selected) { g.setColour (Pal::hot.withAlpha (0.3f)); g.fillRect (0, 0, w, h); }
    auto* prm = proc.apvts.getParameter (b.paramID);
    const bool isBool = dynamic_cast<juce::AudioParameterBool*> (prm) != nullptr;
    g.setFont (uiFont (13.0f));
    g.setColour (Pal::ink);
    g.drawText (b.describe(), 10, 0, 180, h, juce::Justification::centredLeft);
    g.setColour (Pal::hot);
    g.drawText ("->  " + (prm != nullptr ? prm->getName (40) : b.paramID), 200, 0, 300, h, juce::Justification::centredLeft);
    if (isBool)
    {
        g.setColour (Pal::dim);
        g.drawText (b.mode == 1 ? "toggle" : "momentary", 520, 0, 120, h, juce::Justification::centredLeft);
    }
}

//==============================================================================
// Editor
TransmitterEditor::TransmitterEditor (TransmitterProcessor& p)
    : AudioProcessorEditor (&p), proc (p), chain (p), spectrum (p), trackList (p), endingView (p), sampleView (p), midiPage (p)
{
    setLookAndFeel (&look);
    proc.editorOpen = true;

    for (auto* b : { &presetBox, &prevBtn, &nextBtn, &saveBtn, &modeA, &modeB, &endPreset, &keepBtn }) addAndMakeVisible (*b);
    presetBox.onClick = [this] { showPresetMenu(); };
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (1); };
    saveBtn.onClick = [this] { savePresetDialog(); };
    modeA.onClick = [this] { showPage (lastPage); };
    modeB.onClick = [this] { showPage (Ending); };
    keepBtn.onClick = [this] { proc.keepLiveBar(); };
    endPreset.onClick = [this]
    {
        juce::PopupMenu m;
        m.addSectionHeader ("Sets the sound and gives every track a role");
        const auto& n = TransmitterProcessor::endingPresetNames();
        for (int i = 0; i < n.size(); ++i) m.addItem (i + 1, n[i]);
        juce::Component::SafePointer<TransmitterEditor> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&endPreset), [safe] (int r) { if (safe != nullptr && r > 0) safe->proc.applyEndingPreset (r - 1); });
    };

    using K = ParamControl::Kind;
    {
        Row a; a.page = Main; a.title = "Knobs (KeyLab encoders 1-9)"; a.height = 104;
        for (auto& id : TransmitterProcessor::mainKnobIds()) { a.items.push_back (controls.add (new ParamControl (proc, id, K::Knob))); addAndMakeVisible (a.items.back()); }
        rows.push_back (a);
        Row b; b.page = Main; b.title = "Faders (KeyLab faders 1-9)"; b.height = 152;
        for (auto& id : TransmitterProcessor::mainFaderIds()) { b.items.push_back (controls.add (new ParamControl (proc, id, K::Fader))); addAndMakeVisible (b.items.back()); }
        rows.push_back (b);
        static const char* caps[] = { "Stutter", "Roll", "Reverse", "Tape stop", "Oct down", "Oct up", "Scatter", "Explode" };
        const auto& hs = TransmitterProcessor::hitIds();
        for (int k = 0; k < hs.size(); ++k) { pads.push_back (controls.add (new ParamControl (proc, hs[k], K::Pad, caps[k]))); addAndMakeVisible (pads.back()); }
        explodePad = pads.back();
    }
    addRow (Source, "Input", { { "in_mode", K::Menu }, { "mic_level", K::Knob }, { "in_gate", K::Knob }, { "level_match", K::Switch }, { "out_gain", K::Knob } });
    addRow (Source, "Sample (drop a file on the screen)", { { "smp_level", K::Knob }, { "smp_mode", K::Menu }, { "smp_pitch", K::Knob }, { "smp_reverse", K::Switch },
                                                            { "smp_start", K::Knob }, { "smp_length", K::Knob }, { "smp_trigger", K::Pad } });
    addRow (Voice, "Voice (pitch and formant both down = deep narrator)", { { "demon_mix", K::Knob }, { "pitch", K::Knob }, { "formant", K::Knob }, { "growl", K::Knob } });
    addRow (Voice, "Colour", { { "metal", K::Knob }, { "metal_hz", K::Knob }, { "radio", K::Knob } });
    addRow (Vocoder, "Vocoder (play the KeyLab, your voice shapes the synth)", { { "voc_mix", K::Knob }, { "voc_wave", K::Menu }, { "voc_octave", K::Knob }, { "voc_sub", K::Knob },
                                                                                { "voc_detune", K::Knob }, { "voc_wobble", K::Knob }, { "voc_width", K::Knob } });
    addRow (Vocoder, "Envelope and bands", { { "voc_attack", K::Knob }, { "voc_release", K::Knob }, { "voc_shift", K::Knob }, { "voc_response", K::Knob }, { "voc_sib", K::Knob }, { "voc_latch", K::Switch } });
    addRow (Chaos, "Chaos (takes the recording apart, step by step)", { { "chaos_amount", K::Knob }, { "chaos_build", K::Knob }, { "chaos_length", K::Knob }, { "chaos_spread", K::Knob },
                                                                        { "chaos_sync", K::Switch }, { "chaos_div", K::Menu }, { "chaos_free_ms", K::Knob }, { "chaos_snap", K::Switch }, { "chaos_bars", K::Menu } });
    addRow (Chaos, "How often each trick is picked. Variation = another version", { { "w_repeat", K::Knob }, { "w_reverse", K::Knob }, { "w_pitch", K::Knob }, { "w_tape", K::Knob },
                                                                                   { "w_shuffle", K::Knob }, { "w_gate", K::Knob }, { "variation", K::Number } });
    addRow (Texture, "Cloud", { { "cloud_mix", K::Knob }, { "cloud_size", K::Knob }, { "cloud_density", K::Knob }, { "cloud_pitch", K::Knob }, { "cloud_reverse", K::Knob },
                                { "cloud_spread", K::Knob }, { "cloud_freeze", K::Switch }, { "hit_freeze", K::Pad } });
    addRow (Texture, "Tape", { { "tape_wow", K::Knob }, { "tape_flutter", K::Knob }, { "tape_drive", K::Knob }, { "tape_hiss", K::Knob }, { "lofi_crush", K::Knob }, { "lofi_rate", K::Knob }, { "tone_dark", K::Knob } });
    addRow (Space, "Echo", { { "dly_mix", K::Knob }, { "dly_sync", K::Switch }, { "dly_div", K::Menu }, { "dly_ms", K::Knob }, { "dly_fb", K::Knob }, { "dly_tone", K::Knob }, { "dly_wobble", K::Knob }, { "dly_pitch", K::Menu } });
    {
        auto& r = addRow (Space, "Reverb", { { "rev_mix", K::Knob }, { "rev_size", K::Knob }, { "rev_damp", K::Knob }, { "rev_decay", K::Knob }, { "rev_predelay", K::Knob }, { "width", K::Knob }, { "bass_mono", K::Switch } });
        r.split = 5; r.title2 = "Stereo";
    }
    addRow (Ending, "When (same on all linked tracks)", { { "end_on", K::Switch }, { "end_bar", K::Number }, { "end_build", K::Menu }, { "end_len", K::Menu }, { "end_finish", K::Menu }, { "end_after", K::Menu }, { "end_variation", K::Number } });
    {
        auto& r = addRow (Ending, "Sound (same on all linked tracks)", { { "end_density", K::Knob }, { "end_twist", K::Knob }, { "end_space", K::Knob }, { "end_echo", K::Knob },
                                                                        { "end_role", K::Menu }, { "end_amount", K::Knob }, { "end_fuse", K::Knob } });
        r.split = 4; r.title2 = "Only this track";
    }

    for (auto* l : { &nameLabel, &partnerLabel }) { l->setFont (uiFont (11.5f)); l->setColour (juce::Label::textColourId, Pal::dim); addAndMakeVisible (*l); }
    nameEdit.setFont (uiFont (13.0f));
    nameEdit.setText (proc.trackName(), juce::dontSendNotification);
    auto commit = [this] { if (nameEdit.getText().trim() != proc.trackName()) proc.setTrackName (nameEdit.getText().trim(), true); };
    nameEdit.onReturnKey = commit;
    nameEdit.onFocusLost = commit;
    addAndMakeVisible (nameEdit);
    partnerBox.onChange = [this]
    {
        const int i = partnerBox.getSelectedItemIndex();
        if (juce::isPositiveAndBelow (i, (int) partnerIds.size())) proc.setPartner (partnerIds[(size_t) i]);
    };
    addAndMakeVisible (partnerBox);

    chain.onSelect = [this] (int i) { showPage (i); };
    for (juce::Component* c : { (juce::Component*) &chain, (juce::Component*) &spectrum, (juce::Component*) &trackList, (juce::Component*) &endingView,
                                (juce::Component*) &sampleView, (juce::Component*) &midiPage }) addAndMakeVisible (c);

    setSize (1080, 712);
    showPage (Main);
    startTimerHz (20);
}

TransmitterEditor::~TransmitterEditor()
{
    proc.editorOpen = false;
    stopTimer();
    setLookAndFeel (nullptr);
}

TransmitterEditor::Row& TransmitterEditor::addRow (int pg, const juce::String& title, std::initializer_list<std::pair<const char*, ParamControl::Kind>> items, int height)
{
    Row r; r.page = pg; r.title = title; r.height = height;
    for (auto& it : items)
    {
        auto* c = controls.add (new ParamControl (proc, it.first, it.second));
        addAndMakeVisible (c);
        r.items.push_back (c);
    }
    rows.push_back (r);
    return rows.back();
}

void TransmitterEditor::showPage (int index)
{
    page = juce::jlimit (0, (int) Ending, index);
    const bool end = page == Ending;
    if (! end) lastPage = page;
    modeA.setToggleState (! end, juce::dontSendNotification);
    modeB.setToggleState (end, juce::dontSendNotification);
    chain.selected = page;
    for (auto& r : rows) for (auto* c : r.items) c->setVisible (r.page == page);
    for (auto* c : pads) c->setVisible (! end || c == explodePad);
    for (juce::Component* c : { (juce::Component*) &presetBox, (juce::Component*) &prevBtn, (juce::Component*) &nextBtn, (juce::Component*) &saveBtn, (juce::Component*) &chain }) c->setVisible (! end);
    for (juce::Component* c : { (juce::Component*) &trackList, (juce::Component*) &endingView, (juce::Component*) &endPreset, (juce::Component*) &keepBtn, (juce::Component*) &nameLabel,
                                (juce::Component*) &partnerLabel, (juce::Component*) &nameEdit, (juce::Component*) &partnerBox }) c->setVisible (end);
    spectrum.setVisible (! end && page != Source);
    sampleView.setVisible (page == Source);
    midiPage.setVisible (page == Midi);
    if (end) refreshPartners();
    resized();
    repaint();
}

void TransmitterEditor::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop (54).reduced (24, 12);
    header.removeFromLeft (226);
    modeA.setBounds (header.removeFromLeft (112)); modeB.setBounds (header.removeFromLeft (88));
    header.removeFromLeft (24);
    header.removeFromRight (196);
    prevBtn.setBounds (header.removeFromLeft (30)); header.removeFromLeft (4);
    saveBtn.setBounds (header.removeFromRight (58)); header.removeFromRight (4);
    nextBtn.setBounds (header.removeFromRight (30)); header.removeFromRight (4);
    presetBox.setBounds (header);

    screenArea = r.removeFromTop (246).reduced (20, 0);
    auto scr = screenArea.reduced (1);
    auto left = scr.removeFromLeft (page == Ending ? 290 : 200);
    (page == Ending ? (juce::Component&) trackList : (juce::Component&) chain).setBounds (left);
    spectrum.setBounds (scr); endingView.setBounds (scr); sampleView.setBounds (scr);

    auto bottom = r.removeFromBottom (70).reduced (20, 8).withTrimmedBottom (6);
    if (page == Ending)
    {
        explodePad->setBounds (bottom.removeFromRight (260));
        bottom.removeFromRight (10);
        keepBtn.setBounds (bottom.removeFromRight (150).withSizeKeepingCentre (150, 34));
        endPreset.setBounds (bottom.removeFromLeft (190).withSizeKeepingCentre (190, 34));
    }
    else
    {
        const int w = bottom.getWidth() / (int) pads.size();
        for (auto* c : pads) c->setBounds (bottom.removeFromLeft (w));
    }

    auto content = r.reduced (20, 6);
    midiPage.setBounds (content);
    for (auto& row : rows)
    {
        if (row.page != page) continue;
        row.area = content.removeFromTop (row.height + 22);
        content.removeFromTop (6);
        auto ctr = row.area.reduced (8, 0).withTrimmedTop (20);
        int idx = 0;
        for (auto* c : row.items)
        {
            if (idx++ == row.split) { ctr.removeFromLeft (14); row.splitX = ctr.getX(); ctr.removeFromLeft (6); }
            const int w = c->kind == ParamControl::Switch ? 116 : c->kind == ParamControl::Menu ? 130 : c->kind == ParamControl::Number ? 116 : c->kind == ParamControl::Pad ? 108 : 100;
            c->setBounds (ctr.removeFromLeft (w).withSizeKeepingCentre (w, c->kind == ParamControl::Pad ? 46 : ctr.getHeight()));
            ctr.removeFromLeft (3);
        }
        if (page == Ending && row.split == 4)
        {
            auto x = ctr.reduced (6, 0).withWidth (juce::jmin (190, ctr.getWidth() - 12));
            nameLabel.setBounds (x.removeFromTop (18)); nameEdit.setBounds (x.removeFromTop (26)); x.removeFromTop (4);
            partnerLabel.setBounds (x.removeFromTop (18)); partnerBox.setBounds (x.removeFromTop (26));
        }
    }
}

void TransmitterEditor::paint (juce::Graphics& g)
{
    g.fillAll (Pal::body);
    g.setColour (Pal::edge);
    g.drawRect (getLocalBounds(), 1);
    for (auto c : { juce::Point<float> (11.0f, 11.0f), juce::Point<float> ((float) getWidth() - 11.0f, 11.0f),
                    juce::Point<float> (11.0f, (float) getHeight() - 11.0f), juce::Point<float> ((float) getWidth() - 11.0f, (float) getHeight() - 11.0f) })
    {
        g.setColour (Pal::button); g.fillEllipse (c.x - 4.0f, c.y - 4.0f, 8.0f, 8.0f);
        g.setColour (juce::Colour (0xff0c0e0d)); g.drawEllipse (c.x - 4.0f, c.y - 4.0f, 8.0f, 8.0f, 1.0f);
        g.setColour (juce::Colour (0xff6a7470)); g.drawLine (c.x - 2.2f, c.y - 2.2f, c.x + 2.2f, c.y + 2.2f, 1.0f);
    }
    auto header = getLocalBounds().removeFromTop (54).reduced (24, 12);
    g.setColour (Pal::ink);
    g.setFont (uiFont (17.5f));
    g.drawText ("Glizzarine Transmitter 2", header, juce::Justification::centredLeft);

    // version, build date and output level
    auto info = header.removeFromRight (186);
    g.setColour (Pal::dim);
    g.setFont (uiFont (12.0f));
    g.drawText (juce::String (GZT_VERSION) + "   " + juce::String (GZT_BUILD_DATE), info.removeFromTop (16), juce::Justification::centredRight);
    meterArea = info.removeFromBottom (8);
    const float db = gz::gainToDb (proc.meterOut.load());
    g.setColour (Pal::screen); g.fillRect (meterArea);
    g.setColour (db > -1.5f ? Pal::red : Pal::mid);
    g.fillRect (meterArea.toFloat().withWidth ((float) meterArea.getWidth() * juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f)));

    g.setColour (Pal::screen); g.fillRoundedRectangle (screenArea.toFloat(), 4.0f);
    g.setColour (juce::Colour (0xff060908)); g.drawRoundedRectangle (screenArea.toFloat(), 4.0f, 1.5f);
    g.setColour (Pal::line);
    g.fillRect (screenArea.getX() + (page == Ending ? 291 : 201), screenArea.getY() + 1, 1, screenArea.getHeight() - 2);

    g.setFont (uiFont (12.0f));
    for (auto& row : rows)
    {
        if (row.page != page || row.area.isEmpty()) continue;
        auto t = row.area.reduced (12, 2).removeFromTop (16);
        g.setColour (Pal::edge); g.fillRect (row.area.getX() + 8, row.area.getY() - 2, row.area.getWidth() - 16, 1);
        g.setColour (Pal::dim);
        g.drawText (row.title, t, juce::Justification::centredLeft);
        if (row.split >= 0)
        {
            g.drawText (row.title2, t.withLeft (row.splitX + 8), juce::Justification::centredLeft);
            g.setColour (Pal::edge); g.fillRect (row.splitX, row.area.getY() + 6, 1, row.area.getHeight() - 12);
        }
    }
}

void TransmitterEditor::refreshPartners()
{
    const auto tracks = proc.linkedTracks();
    juce::String key = juce::String ((juce::int64) proc.getPartner());
    for (auto& m : tracks) key << "|" << juce::String ((juce::int64) m->uid.load()) << shownName (m);
    if (key == partnerKey) return;
    partnerKey = key;
    partnerBox.clear (juce::dontSendNotification);
    partnerIds.clear();
    partnerBox.addItem ("Nobody", 1); partnerIds.push_back (0);
    int sel = 1;
    for (auto& m : tracks)
    {
        if (proc.isMe (m)) continue;
        partnerIds.push_back (m->uid.load());
        partnerBox.addItem (shownName (m), (int) partnerIds.size());
        if (m->uid.load() == proc.getPartner()) sel = (int) partnerIds.size();
    }
    partnerBox.setSelectedId (sel, juce::dontSendNotification);
}

void TransmitterEditor::timerCallback()
{
    const auto name = proc.currentPresetName();
    if (presetBox.getButtonText() != name) presetBox.setButtonText (name);
    repaint (meterArea);
    if (page == Ending)
    {
        refreshPartners();
        if (! nameEdit.hasKeyboardFocus (true) && nameEdit.getText() != proc.trackName()) nameEdit.setText (proc.trackName(), juce::dontSendNotification);
        keepBtn.setEnabled (proc.liveBarShown() > 0);
    }
}
void TransmitterEditor::filesDropped (const juce::StringArray& files, int, int)
{
    if (files.size() > 0 && proc.loadSample (juce::File (files[0]))) showPage (Source);
}

void TransmitterEditor::stepPreset (int delta)
{
    const int n = proc.getNumPrograms();
    proc.setCurrentProgram ((proc.getCurrentProgram() + delta + n) % n);
}

void TransmitterEditor::showPresetMenu()
{
    juce::PopupMenu menu;
    const auto& list = factoryPresets();
    juce::StringArray cats;
    for (auto& fp : list) cats.addIfNotAlreadyThere (fp.category);
    for (auto& cat : cats)
    {
        juce::PopupMenu sub;
        for (int i = 0; i < (int) list.size(); ++i)
            if (cat == list[(size_t) i].category) sub.addItem (1 + i, list[(size_t) i].name, true, proc.currentPresetName() == list[(size_t) i].name);
        menu.addSubMenu (cat, sub);
    }
    const auto users = TransmitterProcessor::userPresetNames();
    menu.addSeparator();
    if (users.isEmpty()) menu.addItem (-1, "(no presets of your own yet - SAVE)", false);
    juce::PopupMenu del;
    for (int i = 0; i < users.size(); ++i)
    {
        menu.addItem (1000 + i, users[i], true, proc.currentPresetName() == users[i]);
        del.addItem (2000 + i, users[i]);
    }
    menu.addSeparator();
    if (users.size() > 0) menu.addSubMenu ("Delete preset", del);
    menu.addItem (3000, "Open preset folder");

    juce::Component::SafePointer<TransmitterEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetBox), [safe, users] (int r)
    {
        if (safe == nullptr || r <= 0) return;
        auto& self = *safe;
        if (r < 1000) self.proc.setCurrentProgram (r - 1);
        else if (r < 2000) self.proc.loadUserPreset (users[r - 1000]);
        else if (r < 3000) self.proc.deleteUserPreset (users[r - 2000]);
        else if (r == 3000) { TransmitterProcessor::userPresetFolder().createDirectory(); TransmitterProcessor::userPresetFolder().startAsProcess(); }
    });
}

void TransmitterEditor::savePresetDialog()
{
    auto* w = new juce::AlertWindow ("Save preset", "Name of your preset:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.currentPresetName());
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<TransmitterEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (safe == nullptr || result != 1) return;
        const auto name = w->getTextEditorContents ("name").trim();
        if (name.isNotEmpty()) safe->proc.saveUserPreset (name);
    }), true);
}
