#include "PluginEditor.h"
#include "MixData.h"
#include <algorithm>
#include <cmath>

namespace
{
    // Paleta escura com acento verde
    const juce::Colour cBg      { 0xff0a0c0f };
    const juce::Colour cPanel   { 0xff12161b };
    const juce::Colour cLine    { 0xff242a32 };
    const juce::Colour cText    { 0xffe9edf2 };
    const juce::Colour cMuted   { 0xff7b8694 };
    const juce::Colour cAccent  { 0xff22e07a };
    const juce::Colour cGrave   { 0xffff5c8a };
    const juce::Colour cMedio   { 0xfff5b83d };
    const juce::Colour cAgudo   { 0xff35c5f0 };
    const juce::Colour cRed     { 0xffff4a4a };
    const juce::Colour cOrange  { 0xffff8a1f };
    constexpr int vuRefs[3] = { -24, -18, -14 };

    constexpr float dbTop = 0.0f, dbBottom = -36.0f;
    constexpr int W = GainZeroPanel::baseW, H = GainZeroPanel::baseH;

    juce::String U8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

    juce::Colour bandColour (gz::Band b)
    {
        return b == gz::Band::grave ? cGrave : b == gz::Band::medio ? cMedio : cAgudo;
    }

    juce::Font font (float h, bool bold = false)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
    }

    int textWidth (const juce::Font& f, const juce::String& s)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (f, s, 0.0f, 0.0f);
        return (int) std::ceil (ga.getBoundingBox (0, -1, true).getWidth());
    }

    // -9,5  /  -10  (vírgula decimal, arredondado a 0,5)
    juce::String fmt (float v)
    {
        const double r = std::round ((double) v * 2.0) / 2.0;
        juce::String s = juce::exactlyEqual (r, std::floor (r)) ? juce::String ((int) r) : juce::String (r, 1);
        return s.replace (".", ",");
    }
}

GainZeroPanel::GainZeroPanel (GainZeroProcessor& p)
    : proc (p)
{
    setSize (W, H);

    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::trackColourId, cAccent);
    slider.setColour (juce::Slider::backgroundColourId, cLine);
    slider.setColour (juce::Slider::thumbColourId, cText);
    slider.setDoubleClickReturnValue (true, gz::kickDefault);
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "kick", slider);

    for (int v : { -14, -12, -10, -8, -6 })
    {
        auto* b = presetButtons.add (new juce::TextButton (juce::String (v)));
        b->setColour (juce::TextButton::buttonColourId, cPanel);
        b->setColour (juce::TextButton::buttonOnColourId, cAccent);
        b->setColour (juce::TextButton::textColourOffId, cText);
        b->setColour (juce::TextButton::textColourOnId, juce::Colours::black);
        b->onClick = [this, v] { setKick ((float) v); };
        addAndMakeVisible (b);
    }

    // O resized() de setSize() correu antes de os botões existirem
    resized();
    refreshPresets();

    startTimerHz (20);
}

GainZeroPanel::~GainZeroPanel()
{
    stopTimer();
}

float GainZeroPanel::getKick() const
{
    return proc.apvts.getRawParameterValue ("kick")->load();
}

void GainZeroPanel::setKick (float db)
{
    if (auto* p = proc.apvts.getParameter ("kick"))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (db));
        p->endChangeGesture();
    }
}

int GainZeroPanel::getVuRef() const
{
    return juce::jlimit (0, 2, juce::roundToInt (proc.apvts.getRawParameterValue ("vuref")->load()));
}

void GainZeroPanel::setVuRef (int i)
{
    if (auto* p = proc.apvts.getParameter ("vuref"))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (0, 2, i)));
        p->endChangeGesture();
    }
}

int GainZeroPanel::getSel() const
{
    return juce::jlimit (0, gz::numElements - 1,
                         juce::roundToInt (proc.apvts.getRawParameterValue ("sel")->load()));
}

void GainZeroPanel::setSel (int i)
{
    if (auto* p = proc.apvts.getParameter ("sel"))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (0, gz::numElements - 1, i)));
        p->endChangeGesture();
    }
}

float GainZeroPanel::getSelTarget() const
{
    return getKick() + getOffset (getSel());
}

float GainZeroPanel::getOffset (int i) const
{
    return gz::elements[juce::jlimit (0, gz::numElements - 1, i)].offsetDb;
}

void GainZeroPanel::refreshPresets()
{
    const float k = getKick();
    for (auto* b : presetButtons)
        b->setToggleState (std::abs (b->getButtonText().getFloatValue() - k) < 0.01f, juce::dontSendNotification);
}

void GainZeroPanel::resized()
{
    kickValueArea = { 24, 84, 170, 44 };

    int x = 24;
    for (auto* b : presetButtons)
    {
        b->setBounds (x, 134, 50, 26);
        x += 54;
    }

    slider.setBounds (24, 164, 266, 22);
    vuArea = { 304, 66, 350, 120 };
    for (int i = 0; i < 3; ++i)
        vuRefRects[i] = { vuArea.getRight() - 12 - 96 + i * 32, vuArea.getY() + 6, 30, 18 };

    mapArea   = { 24, 192, 560, 510 };
    mapPlot   = mapArea.withTrimmedTop (28).withTrimmedLeft (38).withTrimmedBottom (10).withTrimmedRight (6);
    meterArea = { 596, 192, 62, 510 };
    meterPlot = { meterArea.getX() + 16, mapPlot.getY(), 30, mapPlot.getHeight() };
    listArea  = { 670, 192, 190, 510 };
    readoutArea = { 670, 80, 190, 76 };
}

float GainZeroPanel::dbToY (float db) const
{
    const float t = juce::jlimit (0.0f, 1.0f, (db - dbTop) / (dbBottom - dbTop));
    return (float) mapPlot.getY() + t * (float) mapPlot.getHeight();
}

void GainZeroPanel::timerCallback()
{
    const float p = proc.peakLinear.exchange (0.0f, std::memory_order_relaxed);
    const float db = juce::Decibels::gainToDecibels (p, -100.0f);

    const float prevShown = shownDb, prevHold = holdDb;
    shownDb = std::max (db, shownDb - 1.2f);   // queda ~24 dB/s
    holdDb  = std::max (holdDb, db);

    if (! juce::exactlyEqual (shownDb, prevShown))
    {
        repaint (meterArea);
        repaint (readoutArea);
    }
    else if (! juce::exactlyEqual (holdDb, prevHold))
        repaint (readoutArea);

    const int vuRef = getVuRef();
    const float vu = juce::Decibels::gainToDecibels (proc.vuLinear.load (std::memory_order_relaxed), -100.0f) - (float) vuRefs[vuRef];
    if (vuRef != lastVuRef)
    {
        lastVuRef = vuRef;
        repaint (vuArea);
    }

    if (std::abs (vu - vuDb) > 0.04f)
    {
        vuDb = vu;
        repaint (vuArea);
    }

    const float k = getKick();
    bool changed = false;

    if (getSel() != lastSel)
    {
        lastSel = getSel();
        holdDb = shownDb = -100.0f;   // novo elemento: recomeça a medição
        changed = true;
    }

    if (! juce::exactlyEqual (k, lastKick))
    {
        lastKick = k;
        refreshPresets();
        changed = true;
    }

    if (changed)
    {
        repaint();
    }
}

void GainZeroPanel::mouseDown (const juce::MouseEvent& e)
{
    // Números pequenos de calibração do VU
    for (int i = 0; i < 3; ++i)
        if (vuRefRects[i].contains (e.getPosition()))
        {
            setVuRef (i);
            return;
        }

    // Clicar num elemento da lista escolhe o que este medidor mede
    if (listArea.contains (e.getPosition()))
    {
        const int row = (e.y - (listArea.getY() + 30)) / 28;
        if (e.y >= listArea.getY() + 30 && row >= 0 && row < gz::numElements)
            setSel (row);
        return;
    }

    if (readoutArea.contains (e.getPosition()) || meterArea.contains (e.getPosition()))
    {
        holdDb = shownDb = -100.0f;
        repaint (readoutArea);
        repaint (meterArea);
    }
}

void GainZeroPanel::paint (juce::Graphics& g)
{
    g.fillAll (cBg);

    // Cabeçalho
    g.setColour (cAccent);
    g.fillRoundedRectangle (24.0f, 20.0f, 8.0f, 30.0f, 2.0f);
    g.setColour (cText);
    g.setFont (font (28.0f, true));
    g.drawText ("GAINZERO", 42, 14, 260, 42, juce::Justification::centredLeft);
    g.setColour (cMuted);
    g.setFont (font (13.0f));
    g.drawText (U8 ("TABELA DE MIX · PICO ALVO POR ELEMENTO"), 190, 24, 480, 24, juce::Justification::centredLeft);
    g.drawText ("Nizzorhouxxy Beatz", getWidth() - 224, 24, 200, 24, juce::Justification::centredRight);

    g.setColour (cLine);
    g.drawHorizontalLine (64, 24.0f, (float) getWidth() - 24.0f);

    // Kick
    g.setColour (cMuted);
    g.setFont (font (12.0f, true));
    g.drawText (U8 ("ONDE O TEU KICK ESTÁ A BATER? (PICO)"), 24, 68, 272, 16, juce::Justification::centredLeft);

    g.setColour (cAccent);
    {
        const auto big = font (38.0f, true);
        const auto txt = fmt (getKick());
        const int w = textWidth (big, txt) + 4;
        g.setFont (big);
        g.drawText (txt, kickValueArea.withWidth (w), juce::Justification::centredLeft);
        g.setColour (cMuted);
        g.setFont (font (13.0f));
        g.drawText ("dBFS", kickValueArea.getX() + w + 4, kickValueArea.getY(), 50, kickValueArea.getHeight(),
                    juce::Justification::centredLeft);
    }

    drawMap (g);
    drawMeter (g);
    drawList (g);
    drawReadout (g);
    drawVu (g);
}

void GainZeroPanel::drawMap (juce::Graphics& g)
{
    g.setColour (cPanel);
    g.fillRoundedRectangle (mapArea.toFloat(), 10.0f);

    // Cabeçalhos das bandas
    const float colW = (float) mapPlot.getWidth() / 3.0f;
    const char* names[3] = { "GRAVE", "M\xc3\x89" "DIO", "AGUDO" };
    const gz::Band bands[3] = { gz::Band::grave, gz::Band::medio, gz::Band::agudo };

    for (int i = 0; i < 3; ++i)
    {
        g.setColour (bandColour (bands[i]));
        g.setFont (font (12.0f, true));
        g.drawText (U8 (names[i]), juce::Rectangle<float> ((float) mapPlot.getX() + colW * (float) i, (float) mapArea.getY() + 6.0f, colW, 18.0f),
                    juce::Justification::centred);
    }

    // Grelha de dB
    g.setFont (font (10.0f));
    for (int db = 0; db >= (int) dbBottom; db -= 6)
    {
        const float y = dbToY ((float) db);
        g.setColour (cLine);
        g.drawHorizontalLine ((int) y, (float) mapPlot.getX(), (float) mapPlot.getRight());
        g.setColour (cMuted);
        g.drawText (juce::String (db), mapArea.getX() + 2, (int) y - 7, 32, 14, juce::Justification::centredRight);
    }

    // Faixa do master (-6 a -3)
    {
        const float y1 = dbToY (gz::masterHigh), y2 = dbToY (gz::masterLow);
        g.setColour (cAccent.withAlpha (0.12f));
        g.fillRect ((float) mapPlot.getX(), y1, (float) mapPlot.getWidth(), y2 - y1);
        g.setColour (cAccent.withAlpha (0.8f));
        g.setFont (font (10.0f, true));
        g.drawText (U8 ("MASTER -6 A -3"), mapPlot.getRight() - 112, (int) y1 + 1, 108, 14, juce::Justification::centredRight);
    }

    // Divisórias das colunas
    g.setColour (cLine);
    for (int i = 1; i < 3; ++i)
        g.drawVerticalLine ((int) ((float) mapPlot.getX() + colW * (float) i), (float) mapPlot.getY(), (float) mapPlot.getBottom());

    // Linha do kick
    const float k = getKick();
    {
        // A linha tracejada marca o alvo do elemento que este medidor está a medir
        const float target = getSelTarget();
        const float y = dbToY (target);
        g.setColour (cAccent);
        const float dashes[] = { 6.0f, 4.0f };
        g.drawDashedLine (juce::Line<float> ((float) mapPlot.getX(), y, (float) mapPlot.getRight(), y), dashes, 2, 1.5f);
    }

    // Só o elemento selecionado aparece no gráfico, na sua banda de frequência
    {
        constexpr float chipH = 26.0f;
        const int sel = getSel();
        const auto& e = gz::elements[sel];
        const int c = e.band == gz::Band::grave ? 0 : e.band == gz::Band::medio ? 1 : 2;
        const float top = juce::jlimit ((float) mapPlot.getY(), (float) mapPlot.getBottom() - chipH,
                                        dbToY (getSelTarget()) - chipH * 0.5f);

        const auto r = juce::Rectangle<float> ((float) mapPlot.getX() + colW * (float) c + 4.0f, top, colW - 8.0f, chipH);
        g.setColour (bandColour (e.band));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.setFont (font (13.0f, true));
        g.drawText (U8 (e.shortName), r.reduced (8.0f, 0.0f), juce::Justification::centredLeft);
        g.drawText (fmt (getSelTarget()), r.reduced (8.0f, 0.0f), juce::Justification::centredRight);
    }
}

void GainZeroPanel::drawMeter (juce::Graphics& g)
{
    g.setColour (cPanel);
    g.fillRoundedRectangle (meterArea.toFloat(), 10.0f);

    g.setColour (cMuted);
    g.setFont (font (12.0f, true));
    g.drawText ("PICO", meterArea.getX(), meterArea.getY() + 6, meterArea.getWidth(), 18, juce::Justification::centred);

    const auto track = meterPlot.toFloat();
    g.setColour (cLine);
    g.fillRoundedRectangle (track, 4.0f);

    // Faixa do master
    {
        const float y1 = dbToY (gz::masterHigh), y2 = dbToY (gz::masterLow);
        g.setColour (cAccent.withAlpha (0.18f));
        g.fillRect (track.getX(), y1, track.getWidth(), y2 - y1);
    }

    if (shownDb > dbBottom)
    {
        const float y = dbToY (std::min (shownDb, 0.0f));
        const bool nearTarget = std::abs (shownDb - getSelTarget()) <= gz::toleranceDb;
        g.setColour (shownDb > -0.1f ? juce::Colours::red : (nearTarget ? cAccent : cText.withAlpha (0.85f)));
        g.fillRoundedRectangle (track.getX(), y, track.getWidth(), track.getBottom() - y, 4.0f);
    }

    if (holdDb > dbBottom)
    {
        const float y = dbToY (std::min (holdDb, 0.0f));
        g.setColour (cAccent);
        g.fillRect (track.getX() - 4.0f, y - 1.0f, track.getWidth() + 8.0f, 2.0f);
    }

    // Marca do alvo do elemento selecionado
    {
        const float y = dbToY (getSelTarget());
        g.setColour (cAccent);
        g.drawHorizontalLine ((int) y, (float) meterArea.getX() + 4.0f, track.getX());
        g.drawHorizontalLine ((int) y, track.getRight(), (float) meterArea.getRight() - 4.0f);
    }
}

void GainZeroPanel::drawList (juce::Graphics& g)
{
    g.setColour (cPanel);
    g.fillRoundedRectangle (listArea.toFloat(), 10.0f);

    g.setColour (cMuted);
    g.setFont (font (12.0f, true));
    g.drawText (U8 ("ONDE CADA UM DEVE BATER"), listArea.getX() + 12, listArea.getY() + 6, listArea.getWidth() - 24, 18,
                juce::Justification::centredLeft);

    const float k = getKick();
    const int rowH = 28;
    int y = listArea.getY() + 30;

    for (int i = 0; i < gz::numElements; ++i)
    {
        const auto& e = gz::elements[i];
        const float t = k + getOffset (i);

        if (i == getSel())
        {
            g.setColour (cAccent.withAlpha (0.12f));
            g.fillRoundedRectangle ((float) listArea.getX() + 5.0f, (float) y - 1.0f, (float) listArea.getWidth() - 10.0f, 26.0f, 6.0f);
            g.setColour (cAccent.withAlpha (0.7f));
            g.drawRoundedRectangle ((float) listArea.getX() + 5.0f, (float) y - 1.0f, (float) listArea.getWidth() - 10.0f, 26.0f, 6.0f, 1.0f);
        }

        g.setColour (bandColour (e.band));
        g.fillEllipse ((float) listArea.getX() + 12.0f, (float) y + 9.0f, 8.0f, 8.0f);

        g.setColour (cText);
        g.setFont (font (13.0f));
        g.drawText (U8 (e.name), listArea.getX() + 28, y, listArea.getWidth() - 90, 16, juce::Justification::centredLeft);

        g.setFont (font (13.0f, true));
        g.drawText (fmt (t), listArea.getRight() - 56, y, 44, 16, juce::Justification::centredRight);

        g.setColour (cMuted);
        g.setFont (font (10.0f));
        g.drawText (fmt (t - gz::toleranceDb) + " a " + fmt (t + gz::toleranceDb),
                    listArea.getX() + 28, y + 14, listArea.getWidth() - 40, 12, juce::Justification::centredLeft);

        y += rowH;
        if (i < gz::numElements - 1)
        {
            g.setColour (cLine);
            g.drawHorizontalLine (y - 2, (float) listArea.getX() + 12.0f, (float) listArea.getRight() - 12.0f);
        }
    }

    g.setColour (cMuted);
    g.setFont (font (10.0f));
    g.drawFittedText (U8 ("Clica num elemento para o medir."), listArea.getX() + 12, listArea.getBottom() - 30,
                      listArea.getWidth() - 24, 26, juce::Justification::centredLeft, 2);
}

void GainZeroPanel::drawReadout (juce::Graphics& g)
{

    g.setColour (cMuted);
    g.setFont (font (12.0f, true));
    g.drawText (U8 ("PICO · clica para repor"), readoutArea.getX(), readoutArea.getY() - 12, readoutArea.getWidth(), 16,
                juce::Justification::centredLeft);

    const bool has = holdDb > dbBottom;
    const bool nearKick = has && std::abs (holdDb - getSelTarget()) <= gz::toleranceDb;
    const juce::String who = U8 (gz::elements[getSel()].shortName);

    g.setColour (! has ? cMuted : (holdDb > -0.1f ? juce::Colours::red : (nearKick ? cAccent : cText)));
    const auto big = font (34.0f, true);
    const auto txt = has ? fmt (holdDb) : juce::String ("--");
    const int w = textWidth (big, txt) + 4;
    g.setFont (big);
    g.drawText (txt, readoutArea.getX(), readoutArea.getY() + 6, w, 44, juce::Justification::centredLeft);

    g.setColour (cMuted);
    g.setFont (font (13.0f));
    g.drawText ("dBFS", readoutArea.getX() + w + 4, readoutArea.getY() + 6, 50, 44, juce::Justification::centredLeft);

    g.setFont (font (11.0f));
    g.drawText (has ? (nearKick ? U8 ("no alvo · ") + who + " " + fmt (getSelTarget())
                                : U8 ("fora do alvo · ") + who + " " + fmt (getSelTarget()))
                    : U8 ("a aguardar sinal · ") + who,
                readoutArea.getX(), readoutArea.getY() + 50, readoutArea.getWidth(), 16, juce::Justification::centredLeft);
}

void GainZeroPanel::drawVu (juce::Graphics& g)
{
    g.setColour (cPanel);
    g.fillRoundedRectangle (vuArea.toFloat(), 10.0f);

    g.setColour (cMuted);
    g.setFont (font (12.0f, true));
    g.drawText (U8 ("VU · 0 VU = ") + juce::String (vuRefs[getVuRef()]) + " dBFS", vuArea.getX() + 12, vuArea.getY() + 6, 170, 18,
                juce::Justification::centredLeft);

    // Calibração: números pequenos, clica para mudar
    g.setFont (font (9.0f, true));
    g.setColour (cMuted);
    g.drawText ("CAL.", vuRefRects[0].getX() - 30, vuArea.getY() + 6, 28, 18, juce::Justification::centredRight);
    for (int i = 0; i < 3; ++i)
    {
        const bool on = i == getVuRef();
        if (on)
        {
            g.setColour (cAccent.withAlpha (0.18f));
            g.fillRoundedRectangle (vuRefRects[i].toFloat(), 4.0f);
        }
        g.setColour (on ? cAccent : cMuted);
        g.setFont (font (11.0f, true));
        g.drawText (juce::String (vuRefs[i]), vuRefRects[i], juce::Justification::centred);
    }

    g.setColour (cMuted);
    g.setFont (font (12.0f, true));

    constexpr int firstVu = -20, lastVu = 3, numLeds = lastVu - firstVu + 1;   // -20 .. +3
    const bool has  = vuDb > (float) firstVu - 0.5f;
    const bool over = has && vuDb >= 0.5f;                                      // passou do alvo
    const bool low  = has && vuDb < -10.0f;                                     // ainda longe do alvo

    // Valor numérico
    {
        const auto big = font (30.0f, true);
        const double r = std::round ((double) vuDb * 10.0) / 10.0;
        const juce::String txt = has ? ((r > 0.0 ? "+" : "") + juce::String (r, 1).replace (".", ",")) : juce::String ("--");
        const int w = textWidth (big, txt) + 4;
        g.setColour (! has ? cMuted : (over ? cRed : (low ? cOrange : cAccent)));
        g.setFont (big);
        g.drawText (txt, vuArea.getX() + 12, vuArea.getY() + 26, w, 38, juce::Justification::centredLeft);
        g.setColour (cMuted);
        g.setFont (font (13.0f));
        g.drawText ("VU", vuArea.getX() + 12 + w + 2, vuArea.getY() + 26, 30, 38, juce::Justification::centredLeft);
    }

    // Tira de LEDs: verde até ao alvo (0 VU), vermelho acima
    const float x0 = (float) vuArea.getX() + 12.0f;
    const float innerW = (float) vuArea.getWidth() - 24.0f;
    const float pitch = innerW / (float) numLeds;
    const float ledY = (float) vuArea.getY() + 76.0f, ledH = 18.0f;

    for (int k = 0; k < numLeds; ++k)
    {
        const int v = firstVu + k;
        const bool lit = has && vuDb >= (float) v - 0.5f;
        const auto col = v > 0 ? cRed : (v < -10 ? cOrange : cAccent);   // laranja < -10, verde até ao alvo, vermelho acima
        const auto r = juce::Rectangle<float> (x0 + (float) k * pitch, ledY, pitch - 2.5f, ledH);

        g.setColour (col.withAlpha (lit ? 1.0f : 0.16f));
        g.fillRoundedRectangle (r, 2.0f);

        if (v == 0)   // ponto alvo (sweet spot)
        {
            g.setColour (cText.withAlpha (0.9f));
            g.drawRoundedRectangle (r.expanded (1.5f), 3.0f, 1.2f);

            const float cx = r.getCentreX();
            juce::Path tri;
            tri.addTriangle (cx - 4.0f, ledY - 8.0f, cx + 4.0f, ledY - 8.0f, cx, ledY - 2.5f);
            g.setColour (cAccent);
            g.fillPath (tri);
            g.setFont (font (9.0f, true));
            g.drawText ("ALVO", (int) cx - 20, (int) ledY - 21, 40, 12, juce::Justification::centred);
        }
    }

    // Números da escala VU clássica
    g.setFont (font (10.0f, true));
    for (int v : { -20, -10, -7, -5, -3, 0, 1, 2, 3 })
    {
        const float cx = x0 + (float) (v - firstVu) * pitch + (pitch - 2.5f) * 0.5f;
        g.setColour (v == 0 ? cAccent : (v > 0 ? cRed.withAlpha (0.9f) : cMuted));
        g.drawText ((v > 0 ? "+" : "") + juce::String (v), (int) cx - 16, (int) (ledY + ledH + 4.0f), 32, 12, juce::Justification::centred);
    }
}

// ---------------------------------------------------------------------------
// Janela redimensionável: o painel (880x590) é escalado por transformação,
// por isso o tamanho muda sem refazer o layout e sem custo no áudio.
GainZeroEditor::GainZeroEditor (GainZeroProcessor& p)
    : AudioProcessorEditor (&p), proc (p), panel (p)
{
    // Tamanho guardado no projeto (lido ANTES de mexer nos limites, porque
    // os limites provocam um resized() com o tamanho mínimo); por defeito 80%
    const int w = juce::jlimit (440, 1320, (int) proc.apvts.state.getProperty ("uiWidth", 704));

    addAndMakeVisible (panel);

    setResizeLimits (440, 361, 1320, 1083);
    getConstrainer()->setFixedAspectRatio ((double) GainZeroPanel::baseW / (double) GainZeroPanel::baseH);
    setResizable (true, true);

    setSize (w, juce::roundToInt ((float) w * (float) GainZeroPanel::baseH / (float) GainZeroPanel::baseW));
    ready = true;
}

void GainZeroEditor::resized()
{
    const float scale = (float) getWidth() / (float) GainZeroPanel::baseW;

    panel.setTransform ({});
    panel.setBounds (0, 0, GainZeroPanel::baseW, GainZeroPanel::baseH);
    panel.setTransform (juce::AffineTransform::scale (scale));

    if (ready)
        proc.apvts.state.setProperty ("uiWidth", getWidth(), nullptr);
}
