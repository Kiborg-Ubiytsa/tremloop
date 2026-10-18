#include "StageView.h"

#include <cmath>

namespace tl
{
namespace
{
    const char* const layerName[] = { "Бас", "Помпа", "Слой 3", "Слой 4" };
    const char* const layerAccusative[] = { "бас", "помпу", "слой 3", "слой 4" };
    const sprites::Bitmap* const layerIcon[] = { &sprites::iconBass, &sprites::iconPompe, &sprites::iconSolo, &sprites::iconWave };

    int countLayers (const Engine::View& v, LayerState s)
    {
        int n = 0;
        for (auto l : v.layers) n += l == s ? 1 : 0;
        return n;
    }

    int recordingLayer (const Engine::View& v)
    {
        for (int i = 0; i < Engine::kLayers; ++i)
            if (v.layers[(size_t) i] == LayerState::rec) return i;
        return -1;
    }
}

void StageView::setFrame (const Engine::View& v, double h, double nowSeconds)
{
    const double dt = now > 0.0 ? juce::jlimit (0.0, 0.1, nowSeconds - now) : 0.0;
    now = nowSeconds;
    beatClock += dt * v.bpm / 60.0;
    view = v;
    hold = h;
    django.update (v, nowSeconds);
    repaint();
}

StageView::Layout StageView::layout() const
{
    Layout l;
    auto r = getLocalBounds().reduced (32);
    l.header = r.removeFromTop (64);
    r.removeFromTop (24);
    l.key = r.removeFromBottom (128);
    r.removeFromBottom (24);
    l.help = r.removeFromRight (416);
    r.removeFromRight (24);
    l.now = r.removeFromTop (208);
    r.removeFromTop (24);
    l.layers = r;

    auto h = l.header;
    l.btnAudio = h.removeFromRight (112).withSizeKeepingCentre (112, 44);
    h.removeFromRight (12);
    l.btnTheme = h.removeFromRight (112).withSizeKeepingCentre (112, 44);
    h.removeFromRight (12);
    l.btnMetro = h.removeFromRight (192).withSizeKeepingCentre (192, 44);
    return l;
}

void StageView::paint (juce::Graphics& g)
{
    const auto& p = theme.palette();
    g.fillAll (p.bg);
    const auto l = layout();
    paintHeader (g, l, p);
    paintNow (g, l.now, p);
    paintLayers (g, l.layers, p);
    paintHelp (g, l.help, p);
    paintKey (g, l.key, p);
}

void StageView::paintButton (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& text, bool on,
                             const tokens::Palette& p)
{
    px::notched (g, r, 4, on ? p.brassLedge : p.wellLedge);
    px::notched (g, r.withTrimmedBottom (4), 4, on ? p.brass : p.well);
    px::label (g, text, r.withTrimmedBottom (4), 16.0f, on ? p.onBrass : p.ink, juce::Justification::centred);
}

void StageView::paintHeader (juce::Graphics& g, const Layout& l, const tokens::Palette& p)
{
    auto h = l.header;
    px::bitmap (g, sprites::mark, h.getX(), h.getY() + 8, 3, p.brass);
    h.removeFromLeft (48 + 24);

    auto right = h.removeFromRight (h.getWidth() / 2);
    px::label (g, txt ("Демо-квадрат"), h.removeFromTop (40), 32.0f, p.ink);
    g.setColour (p.inkDim);
    g.setFont (Theme::text (18.0f));
    juce::String meta;
    meta << juce::String (juce::roundToInt (view.bpm)) << " bpm" << txt (" · ") << view.bars << txt (" тактов · ")
         << view.beatsPerBar << "/4" << (view.running ? juce::String() : txt (" · стоим"));
    g.drawText (meta, h, juce::Justification::centredLeft, false);

    // вход: 16 сегментов, шкала −48…0 дБ
    right.removeFromRight (112 + 12 + 112 + 12 + 192 + 24);
    auto meter = right.withSizeKeepingCentre (right.getWidth(), 24);
    const float db = view.inputPeak > 0.0f ? 20.0f * std::log10 (view.inputPeak) : -100.0f;
    const int lit = juce::jlimit (0, 16, (int) std::lround ((db + 48.0f) / 48.0f * 16.0f));
    auto segs = meter.removeFromRight (16 * 12);
    for (int i = 0; i < 16; ++i)
    {
        const float f = (float) (i + 1) / 16.0f;
        auto c = p.well;
        if (i < lit) c = f > 0.9f ? p.velvet : f > 0.7f ? p.brass : p.neon;
        g.setColour (c);
        g.fillRect (segs.getX() + i * 12, segs.getY(), 8, 24);
    }
    meter.removeFromRight (12);
    px::label (g, txt ("Вход"), meter, 8.0f, p.inkDim, juce::Justification::centredRight);

    paintButton (g, l.btnMetro, txt ("Метроном"), view.metronome, p);
    paintButton (g, l.btnTheme, txt ("Тема"), false, p);
    paintButton (g, l.btnAudio, txt ("Звук"), false, p);
}

void StageView::paintNow (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p)
{
    px::notched (g, r, 8, p.panel);
    auto in = r.reduced (32, 24);
    auto counter = in.removeFromLeft (224);
    in.removeFromLeft (24);

    const int bpb = view.beatsPerBar;
    const int beatInBar = (int) std::floor (view.beatPos) % bpb + 1;
    const int bar = (int) std::floor (view.beatPos / bpb) + 1;
    const bool playing = view.running && ! view.countIn;

    juce::String num;
    if (view.countIn) num << txt ("0·") << beatInBar;
    else if (playing) num << bar << txt ("·") << beatInBar;
    else num = txt ("1·1");
    const auto numColour = ! view.running ? p.inkDim : (beatInBar == 1 && playing) ? p.brass : p.ink;
    px::label (g, num, counter.removeFromTop (64), 64.0f, numColour);
    counter.removeFromTop (16);
    auto cells = counter.removeFromTop (32);
    for (int i = 0; i < bpb; ++i)
    {
        auto c = cells.removeFromLeft (32);
        cells.removeFromLeft (8);
        const bool nowCell = view.running && i == beatInBar - 1;
        g.setColour (nowCell ? (view.countIn ? p.inkDim : p.brass) : p.well);
        g.fillRect (c);
        if (i == 0 && ! nowCell)
        {
            g.setColour (p.frame);
            g.drawRect (c, 4);
        }
    }
    counter.removeFromTop (12);
    px::label (g, view.countIn ? txt ("Отсчёт") : txt ("Такт · доля"), counter.removeFromTop (16), 8.0f, p.inkDim);

    django.paint (g, in, p, 4);
}

juce::Rectangle<int> StageView::panel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title,
                                       const juce::String& aside, const tokens::Palette& p)
{
    px::notched (g, r, 8, p.frame);
    auto in = r.reduced (4);
    auto bar = in.removeFromTop (32);
    in.removeFromTop (4);
    g.setColour (p.well);
    g.fillRect (bar);
    px::label (g, title, bar.reduced (12, 0), 16.0f, p.inkDim);
    px::label (g, aside, bar.reduced (12, 0), 8.0f, p.inkDim, juce::Justification::centredRight);
    g.setColour (p.panel);
    g.fillRect (in);
    return in.reduced (16);
}

void StageView::paintLayers (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p)
{
    juce::String aside;
    aside << countLayers (view, LayerState::loop) << txt (" звучит · ") << countLayers (view, LayerState::rec) << txt (" пишется");
    auto body = panel (g, r, txt ("Слои"), aside, p);

    const int next = Engine::firstEmpty (view);
    const double total = (double) view.bars * view.beatsPerBar;
    const bool blinkOn = ((int) (beatClock * 2.0) % 2) == 0;

    for (int i = 0; i < Engine::kLayers; ++i)
    {
        auto row = body.removeFromTop (64);
        body.removeFromTop (12);
        const auto st = view.layers[(size_t) i];
        px::notched (g, row, 4, p.well);
        auto in = row.reduced (8, 8);

        auto tile = in.removeFromLeft (48);
        juce::Colour tileBg = p.panel, tileInk = p.ink;
        if (st == LayerState::loop) { tileBg = p.neon; tileInk = p.onNeon; }
        if (st == LayerState::rec) { tileBg = p.velvet; tileInk = p.onVelvet; }
        g.setColour (tileBg);
        g.fillRect (tile);
        px::bitmap (g, *layerIcon[i], tile.getX() + 8, tile.getY() + 8, 4, tileInk);
        in.removeFromLeft (16);

        // плашка состояния
        juce::String badge = txt ("Пусто");
        juce::Colour bBg = p.well, bInk = p.inkDim;
        bool frameIt = false;
        if (st == LayerState::rec) { badge = txt ("Запись"); bBg = p.velvet; bInk = p.onVelvet; }
        else if (st == LayerState::loop && view.breakOn) { badge = txt ("Брейк"); bBg = p.panel; bInk = p.brass; }
        else if (st == LayerState::loop) { badge = txt ("Петля"); bBg = p.neon; bInk = p.onNeon; }
        else if (i == next && view.armed && view.running) { badge = txt ("Ждёт долю"); bBg = p.panel; bInk = p.brass; frameIt = true; }
        auto b = in.removeFromRight (192).withSizeKeepingCentre (192, 32);
        px::notched (g, b, 4, bBg);
        if (frameIt && blinkOn)
        {
            g.setColour (p.brass);
            g.drawRect (b, 4);
        }
        px::label (g, badge, b, 16.0f, bInk, juce::Justification::centred);
        in.removeFromRight (16);

        juce::String note;
        if (st == LayerState::rec)
        {
            const double done = std::fmod (view.beatPos - view.recFromBeat[(size_t) i] + total, total);
            note << txt ("пишется: такт ") << (int) (done / view.beatsPerBar) + 1 << txt (" из ") << view.bars;
        }
        else if (st == LayerState::loop) note = txt ("звучит каждый квадрат");
        else if (i == next) note = txt ("запишется по пробелу");
        else note = txt ("свободен");

        px::label (g, txt (layerName[i]), in.removeFromTop (24), 16.0f, st == LayerState::empty ? p.inkDim : p.ink);
        g.setColour (p.inkDim);
        g.setFont (Theme::text (14.0f));
        g.drawText (note, in, juce::Justification::centredLeft, true);
    }
}

void StageView::paintHelp (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p)
{
    auto body = panel (g, r, txt ("Управление"), {}, p);
    struct Row { const char* key; const char* what; };
    const Row rows[] = {
        { "Пробел", "тап — следующая реплика, встанет на сильную долю" },
        { "Держать", "0,8 с — назад: отменить запись, снять слой, стоп" },
        { "↑ ↓", "темп ±5, пока стоим" },
        { "← →", "тактов в квадрате, пока стоим" },
        { "M", "метроном" },
        { "T", "тема: клуб или репетиция" },
        { "⌘ ,", "настройки звука" },
    };
    for (const auto& row : rows)
    {
        auto line = body.removeFromTop (52);
        auto key = line.removeFromLeft (112);
        g.setColour (p.brass);
        g.setFont (Theme::text (18.0f, true));
        g.drawText (txt (row.key), key, juce::Justification::topLeft, false);
        g.setColour (p.inkDim);
        g.setFont (Theme::text (16.0f));
        g.drawFittedText (txt (row.what), line, juce::Justification::topLeft, 2);
    }
}

void StageView::paintKey (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p)
{
    const bool armed = view.armed && view.running;
    const bool frameOn = ! armed || ((int) (beatClock * 2.0) % 2) == 0;
    px::notched (g, r, 8, p.wellLedge);
    auto face = r.withTrimmedBottom (4);
    px::notched (g, face, 8, p.panel);
    px::notchedFrame (g, face, frameOn ? p.brass : p.frame);

    auto in = face.reduced (28, 20);
    auto key = in.removeFromLeft (96);
    px::bitmap (g, sprites::iconSpace, key.getCentreX() - 24, key.getY() + 4, 6, p.brass);
    px::label (g, txt ("Пробел"), key.withTrimmedTop (64), 8.0f, p.brass, juce::Justification::centredTop);
    in.removeFromLeft (24);

    auto holdArea = in.removeFromRight (160);
    px::label (g, hold > 0.0 ? txt ("Держишь — назад") : txt ("Держи — назад"), holdArea.removeFromTop (40), 8.0f, p.inkDim,
               juce::Justification::bottomRight);
    holdArea.removeFromTop (8);
    const int on = (int) std::lround (hold * 8.0);
    for (int i = 0; i < 8; ++i)
    {
        g.setColour (i < on ? p.brass : p.well);
        g.fillRect (holdArea.getRight() - (8 - i) * 16 + 4, holdArea.getY(), 12, 16);
    }

    // реплика: что сделает следующий тап
    juce::String cue;
    const int next = Engine::firstEmpty (view);
    const int rec = recordingLayer (view);
    if (! view.running) cue = txt ("Старт: такт отсчёта и запись баса");
    else if (view.countIn) cue = txt ("Отсчёт — дальше сразу запись баса");
    else if (rec >= 0 && next >= 0) cue = txt ("Следом ") + txt (layerAccusative[next]) + txt (" — сразу после этого круга");
    else if (rec >= 0) cue = txt ("Брейк на такт после этого круга");
    else if (next >= 0) cue = txt ("Записать ") + txt (layerAccusative[next]);
    else cue = txt ("Брейк на такт");

    px::label (g, armed ? txt ("Ждёт долю") : txt ("По пробелу"), in.removeFromTop (24), 8.0f, armed ? p.brass : p.inkDim);
    g.setColour (p.ink);
    g.setFont (Theme::text (32.0f, true));
    g.drawFittedText (cue, in, juce::Justification::centredLeft, 2);
}

void StageView::mouseUp (const juce::MouseEvent& e)
{
    const auto l = layout();
    const auto pt = e.getPosition();
    if (l.btnAudio.contains (pt) && onAudioSettings) onAudioSettings();
    else if (l.btnTheme.contains (pt) && onToggleTheme) onToggleTheme();
    else if (l.btnMetro.contains (pt) && onToggleMetronome) onToggleMetronome();
}
} // namespace tl
