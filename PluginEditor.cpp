#include "PluginEditor.h"
#include <cmath>

namespace
{
    juce::Font boldFont (float h)  { return juce::Font (juce::FontOptions (h, juce::Font::bold)); }
    juce::Font plainFont (float h) { return juce::Font (juce::FontOptions (h)); }

    juce::String formatHz (float hz)
    {
        if (hz >= 1000.0f)
            return juce::String (hz / 1000.0f, 1) + " kHz";

        return juce::String (juce::roundToInt (hz)) + " Hz";
    }

    float levelToMeter (float gain)
    {
        const float db = juce::Decibels::gainToDecibels (gain, -60.0f);
        return juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    }

    const char* const modeNames[3] = { "TUBE", "TAPE", "TRANSISTOR" };
}

//==============================================================================
VelvetLookAndFeel::VelvetLookAndFeel()
{
    setColour (juce::ComboBox::textColourId,  VSColour::ink);
    setColour (juce::ComboBox::arrowColourId, VSColour::ink);
    setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);

    setColour (juce::PopupMenu::backgroundColourId, VSColour::cream);
    setColour (juce::PopupMenu::textColourId, VSColour::ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, VSColour::orange);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);

    setColour (juce::Slider::textBoxTextColourId, VSColour::ink);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, VSColour::orange.withAlpha (0.35f));

    setColour (juce::Label::textColourId, VSColour::ink);
    setColour (juce::TextEditor::textColourId, VSColour::ink);
    setColour (juce::TextEditor::backgroundColourId, VSColour::creamHi);
    setColour (juce::CaretComponent::caretColourId, VSColour::orange);
}

void VelvetLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float startAngle, float endAngle,
                                          juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    const float outer = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float arcR = outer - 1.5f;
    const float bodyR = outer - 9.0f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    // Anillo de valor
    juce::Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (VSColour::edge.withAlpha (0.45f));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (sliderPos > 0.001f)
    {
        juce::Path value;
        value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, angle, true);
        g.setColour (VSColour::orange);
        g.strokePath (value, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Cuerpo de la perilla
    g.setColour (juce::Colours::black.withAlpha (0.20f));
    g.fillEllipse (c.x - bodyR, c.y - bodyR + 3.0f, bodyR * 2.0f, bodyR * 2.0f);

    g.setGradientFill (juce::ColourGradient (VSColour::creamHi, c.x, c.y - bodyR,
                                             juce::Colour (0xffc4beb0), c.x, c.y + bodyR, false));
    g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    g.setColour (VSColour::edge);
    g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.2f);

    // Indicador
    juce::Path pointer;
    pointer.addRoundedRectangle (-1.75f, -bodyR + 4.0f, 3.5f, bodyR * 0.48f, 1.75f);
    g.setColour (VSColour::ink);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

void VelvetLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float minSliderPos, float maxSliderPos,
                                          juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
        return;
    }

    const float cx = (float) x + (float) width * 0.5f;
    const float top = (float) y + 2.0f;
    const float bottom = (float) (y + height) - 2.0f;

    // Ranura
    const juce::Rectangle<float> groove (cx - 3.5f, top, 7.0f, bottom - top);
    g.setColour (VSColour::display);
    g.fillRoundedRectangle (groove, 3.5f);

    // Relleno naranja desde abajo hasta el pulgar
    const float fillTop = juce::jlimit (top, bottom, sliderPos);
    const juce::Rectangle<float> fill (groove.getX() + 1.5f, fillTop, groove.getWidth() - 3.0f, bottom - fillTop - 1.5f);
    if (fill.getHeight() > 1.0f)
    {
        g.setGradientFill (juce::ColourGradient (VSColour::orangeHi, 0.0f, fill.getY(),
                                                 VSColour::orangeLo, 0.0f, fill.getBottom(), false));
        g.fillRoundedRectangle (fill, 2.0f);
    }

    // Marcas
    g.setColour (VSColour::ink.withAlpha (0.35f));
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = top + 8.0f + (bottom - top - 16.0f) * (float) i / 10.0f;
        g.drawLine (cx - 17.0f, ty, cx - 11.0f, ty, 1.0f);
        g.drawLine (cx + 11.0f, ty, cx + 17.0f, ty, 1.0f);
    }

    // Pulgar
    juce::Rectangle<float> thumb (0.0f, 0.0f, 38.0f, 20.0f);
    thumb.setCentre (cx, sliderPos);

    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.fillRoundedRectangle (thumb.translated (0.0f, 2.5f), 6.0f);

    g.setGradientFill (juce::ColourGradient (VSColour::creamHi, 0.0f, thumb.getY(),
                                             juce::Colour (0xffc4beb0), 0.0f, thumb.getBottom(), false));
    g.fillRoundedRectangle (thumb, 6.0f);

    g.setColour (VSColour::edge);
    g.drawRoundedRectangle (thumb, 6.0f, 1.2f);

    g.setColour (VSColour::orange);
    g.fillRoundedRectangle (thumb.getX() + 7.0f, thumb.getCentreY() - 1.0f, thumb.getWidth() - 14.0f, 2.0f, 1.0f);
}

int VelvetLookAndFeel::getSliderThumbRadius (juce::Slider& s)
{
    return s.isVertical() ? 11 : LookAndFeel_V4::getSliderThumbRadius (s);
}

void VelvetLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                              bool highlighted, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (3.0f);
    const float corner = r.getHeight() * 0.5f;
    const bool on = b.getToggleState();

    juce::Colour top = on ? VSColour::orangeHi : VSColour::creamHi;
    juce::Colour bot = on ? VSColour::orangeLo : VSColour::creamLo;

    if (highlighted && ! on) { top = top.brighter (0.05f); bot = bot.brighter (0.05f); }
    if (down)                { top = top.darker (0.08f);   bot = bot.darker (0.08f); }

    if (on)
    {
        g.setColour (VSColour::orange.withAlpha (0.25f));
        g.drawRoundedRectangle (r.expanded (1.5f), corner + 1.5f, 2.0f);
    }

    g.setGradientFill (juce::ColourGradient (top, 0.0f, r.getY(), bot, 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);

    g.setColour (on ? juce::Colour (0xffa8460f) : VSColour::edge);
    g.drawRoundedRectangle (r, corner, 1.2f);
}

void VelvetLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (boldFont (13.0f));
    g.setColour (b.getToggleState() ? juce::Colours::white : VSColour::ink);
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (8, 2), juce::Justification::centred, 1);
}

void VelvetLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                      int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    const float corner = r.getHeight() * 0.5f;

    g.setGradientFill (juce::ColourGradient (VSColour::creamHi, 0.0f, r.getY(),
                                             VSColour::creamLo, 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);

    g.setColour (VSColour::edge);
    g.drawRoundedRectangle (r, corner, 1.2f);

    const float cx = (float) width - 18.0f;
    const float cy = (float) height * 0.5f;
    juce::Path arrow;
    arrow.addTriangle (cx - 5.0f, cy - 2.5f, cx + 5.0f, cy - 2.5f, cx, cy + 3.5f);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.fillPath (arrow);
}

void VelvetLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (16, 1, box.getWidth() - 40, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

//==============================================================================
VelvetSpectreAudioProcessorEditor::VelvetSpectreAudioProcessorEditor (VelvetSpectreAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), presetSelector (p.apvts)
{
    setLookAndFeel (&lnf);
    setSize (760, 460);

    for (auto* k : { &xLowKnob, &xHighKnob, &dLowKnob, &dMidKnob, &dHighKnob })
        configureKnob (*k);

    for (auto* f : { &mixFader, &trimFader })
        configureFader (*f);

    xLowAtt  = std::make_unique<SliderAttachment> (p.apvts, VS::ID::xoverLow,  xLowKnob);
    xHighAtt = std::make_unique<SliderAttachment> (p.apvts, VS::ID::xoverHigh, xHighKnob);
    dLowAtt  = std::make_unique<SliderAttachment> (p.apvts, VS::ID::driveLow,  dLowKnob);
    dMidAtt  = std::make_unique<SliderAttachment> (p.apvts, VS::ID::driveMid,  dMidKnob);
    dHighAtt = std::make_unique<SliderAttachment> (p.apvts, VS::ID::driveHigh, dHighKnob);
    mixAtt   = std::make_unique<SliderAttachment> (p.apvts, VS::ID::mix,       mixFader);
    trimAtt  = std::make_unique<SliderAttachment> (p.apvts, VS::ID::trim,      trimFader);

    // Formato de los valores numéricos (se asigna después de los attachments)
    auto hzText  = [] (double v) { return formatHz ((float) v); };
    auto hzParse = [] (const juce::String& t)
    {
        double v = t.getDoubleValue();
        if (t.containsIgnoreCase ("k")) v *= 1000.0;
        return v;
    };
    auto pctText  = [] (double v) { return juce::String (juce::roundToInt (v)) + " %"; };
    auto pctParse = [] (const juce::String& t) { return t.getDoubleValue(); };

    for (auto* k : { &xLowKnob, &xHighKnob })
    {
        k->textFromValueFunction = hzText;
        k->valueFromTextFunction = hzParse;
        k->updateText();
    }

    for (auto* k : { &dLowKnob, &dMidKnob, &dHighKnob, &mixFader })
    {
        k->textFromValueFunction = pctText;
        k->valueFromTextFunction = pctParse;
        k->updateText();
    }

    trimFader.textFromValueFunction = [] (double v)
    {
        return juce::String (v, 1) + " dB";
    };
    trimFader.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue(); };
    trimFader.updateText();

    // Botones de modo (estilo pastilla, naranja al activarse)
    for (int i = 0; i < 3; ++i)
    {
        auto& btn = modeButtons[i];
        btn.setButtonText (modeNames[i]);
        btn.setClickingTogglesState (true);
        btn.setRadioGroupId (1001);
        btn.onClick = [this, i]
        {
            if (modeButtons[i].getToggleState())
                setModeParam (i);
        };
        addAndMakeVisible (btn);
    }

    addAndMakeVisible (presetSelector);

    syncModeButtons();
    startTimerHz (30);
}

VelvetSpectreAudioProcessorEditor::~VelvetSpectreAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VelvetSpectreAudioProcessorEditor::configureKnob (juce::Slider& s)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                           juce::MathConstants<float>::pi * 2.75f, true);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 20);
    s.setTextBoxIsEditable (true);
    addAndMakeVisible (s);
}

void VelvetSpectreAudioProcessorEditor::configureFader (juce::Slider& s)
{
    s.setSliderStyle (juce::Slider::LinearVertical);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 20);
    s.setTextBoxIsEditable (true);
    addAndMakeVisible (s);
}

void VelvetSpectreAudioProcessorEditor::setModeParam (int modeIndex)
{
    if (auto* param = proc.apvts.getParameter (VS::ID::mode))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 ((float) modeIndex));
        param->endChangeGesture();
    }
}

void VelvetSpectreAudioProcessorEditor::syncModeButtons()
{
    const int m = juce::jlimit (0, 2, juce::roundToInt (proc.apvts.getRawParameterValue (VS::ID::mode)->load()));

    for (int i = 0; i < 3; ++i)
        if (modeButtons[i].getToggleState() != (i == m))
            modeButtons[i].setToggleState (i == m, juce::dontSendNotification);
}

void VelvetSpectreAudioProcessorEditor::timerCallback()
{
    meterIn  = juce::jmax (levelToMeter (proc.getInputLevel()),  meterIn  * 0.90f);
    meterOut = juce::jmax (levelToMeter (proc.getOutputLevel()), meterOut * 0.90f);

    for (int b = 0; b < 3; ++b)
    {
        const float target = juce::jlimit (0.0f, 1.0f, std::sqrt (proc.getBandActivity (b)) * 1.2f);
        bandDisp[b] = juce::jmax (target, bandDisp[b] * 0.88f);
    }

    syncModeButtons();

    repaint (displayBounds);
    repaint (meterInBounds.expanded (2));
    repaint (meterOutBounds.expanded (2));
}

//==============================================================================
void VelvetSpectreAudioProcessorEditor::resized()
{
    const int w = getWidth();

    presetSelector.setBounds (w - 24 - 230, 16, 230, 30);

    cardBounds    = { 118, 78, w - 236, 176 };
    displayBounds = cardBounds.reduced (14);

    mixFader.setBounds (22, 96, 64, 284);
    trimFader.setBounds (w - 22 - 64, 96, 64, 284);

    meterInBounds  = { 92, 106, 8, 244 };
    meterOutBounds = { w - 100, 106, 8, 244 };

    // Fila de perillas
    juce::Slider* knobs[5] = { &xLowKnob, &xHighKnob, &dLowKnob, &dMidKnob, &dHighKnob };
    const int colW = cardBounds.getWidth() / 5;
    const int x0 = cardBounds.getX() + (cardBounds.getWidth() - colW * 5) / 2;

    for (int i = 0; i < 5; ++i)
        knobs[i]->setBounds (x0 + i * colW, 284, colW, 98);

    // Botones de modo
    const int btnW = 120, btnH = 32, gap = 14;
    const int totalW = btnW * 3 + gap * 2;
    const int bx = (w - totalW) / 2;

    for (int i = 0; i < 3; ++i)
        modeButtons[i].setBounds (bx + i * (btnW + gap), 396, btnW, btnH);
}

void VelvetSpectreAudioProcessorEditor::drawMeter (juce::Graphics& g, juce::Rectangle<int> area, float level01)
{
    const auto rf = area.toFloat();
    g.setColour (VSColour::display);
    g.fillRoundedRectangle (rf, 4.0f);

    auto fill = rf.reduced (1.5f);
    fill = fill.removeFromBottom (fill.getHeight() * juce::jlimit (0.0f, 1.0f, level01));

    if (fill.getHeight() > 1.0f)
    {
        g.setGradientFill (juce::ColourGradient (VSColour::orangeHi, 0.0f, rf.getY(),
                                                 VSColour::orangeLo, 0.0f, rf.getBottom(), false));
        g.fillRoundedRectangle (fill, 2.5f);
    }
}

void VelvetSpectreAudioProcessorEditor::drawDisplay (juce::Graphics& g, juce::Rectangle<float> area)
{
    auto get = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };

    const float xl = get (VS::ID::xoverLow);
    const float xh = get (VS::ID::xoverHigh);
    const float drv[3] = { get (VS::ID::driveLow), get (VS::ID::driveMid), get (VS::ID::driveHigh) };
    const int mode = juce::jlimit (0, 2, juce::roundToInt (get (VS::ID::mode)));

    const char* names[3] = { "LOW", "MID", "HIGH" };
    const juce::String ranges[3] = { "< " + formatHz (xl),
                                     formatHz (xl) + " - " + formatHz (xh),
                                     "> " + formatHz (xh) };

    // Fondo del display
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff353431), 0.0f, area.getY(),
                                             VSColour::display, 0.0f, area.getBottom(), false));
    g.fillRoundedRectangle (area, 9.0f);
    g.setColour (juce::Colour (0xff12110f));
    g.drawRoundedRectangle (area, 9.0f, 1.5f);

    // Cabecera del display
    auto inner = area.reduced (12.0f, 8.0f);
    auto header = inner.removeFromTop (16.0f);
    g.setFont (boldFont (11.0f));
    g.setColour (juce::Colour (0xffa8a294));
    g.drawText ("HARMONIC EXCITER  -  3 BANDS", header, juce::Justification::centredLeft, false);
    g.setColour (VSColour::orange);
    g.drawText (juce::String (modeNames[mode]), header, juce::Justification::centredRight, false);

    // Tres columnas: banda, drive en %, rango y actividad
    inner.removeFromTop (4.0f);
    const float colW = inner.getWidth() / 3.0f;

    for (int b = 0; b < 3; ++b)
    {
        auto col = inner.withX (inner.getX() + colW * (float) b).withWidth (colW);

        if (b > 0)
        {
            g.setColour (juce::Colour (0xff45443f));
            g.drawLine (col.getX(), col.getY() + 4.0f, col.getX(), col.getBottom() - 4.0f, 1.0f);
        }

        auto c = col.reduced (10.0f, 0.0f);

        g.setFont (boldFont (12.0f));
        g.setColour (juce::Colour (0xffa8a294));
        g.drawText (names[b], c.removeFromTop (16.0f), juce::Justification::centred, false);

        g.setFont (boldFont (40.0f));
        g.setColour (drv[b] > 0.05f ? VSColour::orangeHi : juce::Colour (0xff8c877a));
        g.drawText (juce::String (juce::roundToInt (drv[b])) + "%", c.removeFromTop (48.0f),
                    juce::Justification::centred, false);

        g.setFont (plainFont (12.0f));
        g.setColour (juce::Colour (0xffc9c3b5));
        g.drawText (ranges[b], c.removeFromTop (16.0f), juce::Justification::centred, false);

        // Barra de actividad armónica
        auto bar = c.removeFromTop (14.0f).withTrimmedTop (8.0f);
        g.setColour (juce::Colour (0xff3b3a36));
        g.fillRoundedRectangle (bar, 3.0f);

        auto barFill = bar.withWidth (bar.getWidth() * bandDisp[b]);
        if (barFill.getWidth() > 1.0f)
        {
            g.setColour (VSColour::orange);
            g.fillRoundedRectangle (barFill, 3.0f);
        }
    }
}

void VelvetSpectreAudioProcessorEditor::paint (juce::Graphics& g)
{
    const int w = getWidth();
    const int h = getHeight();

    // Fondo: gradiente vertical crema -> gris cálido
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff3eee2), 0.0f, 0.0f,
                                             juce::Colour (0xffbfb9ab), 0.0f, (float) h, false));
    g.fillAll();

    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.35f), 0.0f, 0.0f,
                                             juce::Colours::transparentWhite, 0.0f, 140.0f, false));
    g.fillRect (0, 0, w, 140);

    // Título
    juce::AttributedString title;
    title.append ("VelvetSpectre", boldFont (30.0f), VSColour::ink);
    title.append ("  by Vidal", plainFont (16.0f), VSColour::orangeLo);
    title.setJustification (juce::Justification::centredLeft);
    title.draw (g, juce::Rectangle<float> (26.0f, 12.0f, (float) (presetSelector.getX() - 40), 40.0f));

    // Tarjeta central con sombra suave
    const auto card = cardBounds.toFloat();
    for (int i = 6; i >= 1; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.035f));
        g.fillRoundedRectangle (card.expanded ((float) i).translated (0.0f, 3.0f), 14.0f + (float) i);
    }

    g.setGradientFill (juce::ColourGradient (VSColour::creamHi, 0.0f, card.getY(),
                                             juce::Colour (0xffe6e0d2), 0.0f, card.getBottom(), false));
    g.fillRoundedRectangle (card, 14.0f);
    g.setColour (VSColour::edge);
    g.drawRoundedRectangle (card, 14.0f, 1.2f);

    drawDisplay (g, displayBounds.toFloat());

    // Nombres de las perillas
    const char* knobNames[5] = { "LOW XOVER", "HIGH XOVER", "LOW DRIVE", "MID DRIVE", "HIGH DRIVE" };
    const juce::Slider* knobs[5] = { &xLowKnob, &xHighKnob, &dLowKnob, &dMidKnob, &dHighKnob };

    g.setFont (boldFont (11.0f));
    g.setColour (VSColour::inkSoft);

    for (int i = 0; i < 5; ++i)
        g.drawText (knobNames[i], knobs[i]->getX(), 266, knobs[i]->getWidth(), 16,
                    juce::Justification::centred, false);

    // Nombres de los faders
    g.drawText ("MIX",  mixFader.getX(),  76, mixFader.getWidth(),  16, juce::Justification::centred, false);
    g.drawText ("TRIM", trimFader.getX(), 76, trimFader.getWidth(), 16, juce::Justification::centred, false);

    // Medidores (entrada junto a Mix, salida junto a Trim)
    drawMeter (g, meterInBounds, meterIn);
    drawMeter (g, meterOutBounds, meterOut);

    g.setFont (plainFont (10.0f));
    g.setColour (VSColour::inkSoft.withAlpha (0.8f));
    g.drawText ("IN",  meterInBounds.getX() - 8,  meterInBounds.getBottom() + 3, 24, 12, juce::Justification::centred, false);
    g.drawText ("OUT", meterOutBounds.getX() - 8, meterOutBounds.getBottom() + 3, 24, 12, juce::Justification::centred, false);

    // Pie
    g.setFont (plainFont (10.0f));
    g.setColour (VSColour::inkSoft.withAlpha (0.8f));
    g.drawText ("Multiband Harmonic Exciter  -  2x oversampled", 0, h - 22, w, 14,
                juce::Justification::centred, false);
}
