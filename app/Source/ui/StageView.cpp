#include "StageView.h"

#include <cmath>

namespace tl
{
namespace
{
    const sprites::Bitmap& iconFor (const fx::Params& p)
    {
        if (p.kind == fx::Kind::bass) return sprites::iconBass;
        if (p.kind == fx::Kind::pompe) return sprites::iconPompe;
        return sprites::iconSolo;
    }

    int countLayers (const Engine::View& v, LayerState s)
    {
        int n = 0;
        for (int i = 0; i < v.songLayers; ++i) n += v.layers[(size_t) i] == s ? 1 : 0;
        return n;
    }
}

const Song& StageView::song() const
{
    static const Song empty;
    if (frame.setlist == nullptr || frame.setlist->size() == 0) return empty;
    return (*frame.setlist)[frame.songIndex];
}

void StageView::setFrame (const Frame& f)
{
    const double dt = frame.now > 0.0 ? juce::jlimit (0.0, 0.1, f.now - frame.now) : 0.0;
    beatClock += dt * f.v.bpm / 60.0;
    frame = f;
    django.update (f.v, f.now);
    repaint();
}

StageView::Layout StageView::layout() const
{
    Layout l;
    const int H = getHeight(), W = getWidth();
    l.compact = H < 900;
    const int m = l.compact ? 24 : 32;
    l.gap = l.compact ? 16 : 24;
    auto r = getLocalBounds().reduced (m);

    l.header = r.removeFromTop (64);
    r.removeFromTop (l.gap);
    l.key = r.removeFromBottom (l.compact ? 104 : 128);
    r.removeFromBottom (l.gap);
    l.setlist = r.removeFromRight (W >= 1400 ? 416 : 352);
    l.setlistTitle = l.setlist.withHeight (40);
    r.removeFromRight (l.gap);

    const int nowH = juce::jlimit (176, 240, (int) std::lround (r.getHeight() * 0.42));
    l.now = r.removeFromTop (nowH);
    r.removeFromTop (l.gap);
    l.layers = r;

    auto in = l.now.reduced (24, 20);
    l.counter = in.removeFromLeft (208);
    in.removeFromLeft (24);
    l.dj = in;

    auto h = l.header;
    auto take = [&h] (int w) { auto b = h.removeFromRight (w).withSizeKeepingCentre (w, 44); h.removeFromRight (8); return b; };
    l.btnAudio = take (96);
    l.btnTheme = take (96);
    l.btnCues = take (144);
    l.btnMetro = take (160);
    h.removeFromRight (16);
    l.meter = h.removeFromRight (W >= 1300 ? 200 : 140);
    h.removeFromRight (16);
    l.title = h;
    return l;
}

juce::Rectangle<int> StageView::area (Area a) const
{
    const auto l = layout();
    switch (a)
    {
        case Area::header:  return l.header;
        case Area::now:     return l.now;
        case Area::layers:  return l.layers;
        case Area::setlist: return l.setlist;
        case Area::key:     return l.key;
    }
    return {};
}

juce::Point<int> StageView::djangoHome() const
{
    return DjangoStage::homeTopLeft (layout().dj, 4);
}

void StageView::paint (juce::Graphics& g)
{
    const auto& p = theme.palette();
    g.fillAll (p.bg);
    const auto l = layout();
    paintHeader (g, l, p);
    paintNow (g, l, p);
    paintLayers (g, l.layers, p);
    paintSetlist (g, l.setlist, p);
    paintKey (g, l.key, p);
}

void StageView::paintHeader (juce::Graphics& g, const Layout& l, const tokens::Palette& p)
{
    auto t = l.title;
    px::bitmap (g, sprites::mark, t.getX(), t.getY() + 8, 3, p.brass);
    t.removeFromLeft (48 + 20);
    const float titleSize = t.getWidth() >= 15 * 32 ? 32.0f : 24.0f;
    px::label (g, song().title, t.removeFromTop (40), titleSize, p.ink);
    px::text (g, song().meta() + (frame.v.running ? juce::String() : txt (" · стоим")), t, 16.0f, p.inkDim);

    // вход: 16 сегментов, шкала −48…0 дБ
    auto meter = l.meter;
    px::text (g, txt ("ВХОД"), meter.removeFromTop (22), 13.0f, p.inkDim, juce::Justification::bottomLeft, true);
    meter.removeFromTop (6);
    const float db = frame.v.inputPeak > 0.0f ? 20.0f * std::log10 (frame.v.inputPeak) : -100.0f;
    const int lit = juce::jlimit (0, 16, (int) std::lround ((db + 48.0f) / 48.0f * 16.0f));
    const int seg = juce::jmax (4, (meter.getWidth() + 4) / 16 - 4);
    for (int i = 0; i < 16; ++i)
    {
        const float f = (float) (i + 1) / 16.0f;
        auto c = p.brick;
        if (i < lit) c = f > 0.9f ? p.velvet : f > 0.7f ? p.brass : p.neon;
        g.setColour (c);
        g.fillRect (meter.getX() + i * (seg + 4), meter.getY(), seg, 20);
    }

    px::button (g, l.btnMetro, txt ("Метроном"), frame.v.metronome, p);
    px::button (g, l.btnCues, txt ("Сигналы"), frame.v.cueSounds, p);
    px::button (g, l.btnTheme, txt ("Тема"), false, p);
    px::button (g, l.btnAudio, txt ("Звук"), false, p);
}

void StageView::paintNow (juce::Graphics& g, const Layout& l, const tokens::Palette& p)
{
    const auto& v = frame.v;
    px::notched (g, l.now, 8, p.panel);
    auto counter = l.counter;

    const int bpb = juce::jmax (1, v.beatsPerBar);
    const int beatInBar = (int) std::floor (v.beatPos) % bpb + 1;
    const int bar = (int) std::floor (v.beatPos / bpb) + 1;
    const bool playing = v.running && ! v.countIn;

    juce::String num;
    if (v.countIn) num << txt ("0·") << beatInBar;
    else if (playing) num << bar << txt ("·") << beatInBar;
    else num = txt ("1·1");
    const auto numColour = ! v.running ? p.inkDim : (beatInBar == 1 && playing) ? p.brass : p.ink;
    px::label (g, num, counter.removeFromTop (64), 64.0f, numColour);
    counter.removeFromTop (16);

    const int cell = juce::jmin (32, (counter.getWidth() - (bpb - 1) * 8) / bpb);
    auto cells = counter.removeFromTop (cell);
    for (int i = 0; i < bpb; ++i)
    {
        auto c = cells.removeFromLeft (cell);
        cells.removeFromLeft (8);
        const bool nowCell = v.running && i == beatInBar - 1;
        g.setColour (nowCell ? (v.countIn ? p.ink : p.brass) : p.brick);
        g.fillRect (c);
        if (i == 0 && ! nowCell)
        {
            g.setColour (p.inkDim);
            g.drawRect (c, 4);
        }
    }
    counter.removeFromTop (10);
    px::text (g, v.countIn ? txt ("ОТСЧЁТ") : txt ("ТАКТ · ДОЛЯ"), counter.removeFromTop (20), 14.0f, p.inkDim,
              juce::Justification::centredLeft, true);

    django.paint (g, l.dj, p, 4);
}

juce::Rectangle<int> StageView::panel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title,
                                       const juce::String& aside, const tokens::Palette& p)
{
    px::notched (g, r, 8, p.frame);
    auto in = r.reduced (4);
    auto bar = in.removeFromTop (36);
    in.removeFromTop (4);
    g.setColour (p.well);
    g.fillRect (bar);
    px::label (g, title, bar.reduced (12, 0), 16.0f, p.ink);
    px::text (g, aside, bar.reduced (12, 0), 14.0f, p.inkDim, juce::Justification::centredRight, true);
    g.setColour (p.panel);
    g.fillRect (in);
    return in.reduced (16, 12);
}

void StageView::paintLayers (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p)
{
    const auto& v = frame.v;
    const auto& s = song();
    const int rows = juce::jlimit (1, Engine::kLayers, juce::jmin (v.songLayers, s.layers.size()));
    juce::String aside;
    aside << countLayers (v, LayerState::loop) << txt (" звучит · ") << countLayers (v, LayerState::rec) << txt (" пишется");
    auto body = panel (g, r, txt ("Слои"), aside, p);

    const int gap = 8;
    const int rowH = juce::jlimit (40, 72, (body.getHeight() - (rows - 1) * gap) / rows);
    const double total = (double) v.bars * v.beatsPerBar;
    const bool blinkOn = ((int) (beatClock * 2.0) % 2) == 0;

    for (int i = 0; i < rows; ++i)
    {
        auto row = body.removeFromTop (rowH);
        body.removeFromTop (gap);
        const auto st = v.layers[(size_t) i];
        const auto& sl = s.layers[i];
        px::notched (g, row, 4, p.well);
        auto in = row.reduced (8, 6);

        const int tileSide = juce::jmin (in.getHeight(), 56);
        auto tile = in.removeFromLeft (tileSide).withSizeKeepingCentre (tileSide, tileSide);
        juce::Colour tileBg = p.panel, tileInk = p.ink;
        if (st == LayerState::loop) { tileBg = p.neon; tileInk = p.onNeon; }
        if (st == LayerState::rec) { tileBg = p.velvet; tileInk = p.onVelvet; }
        g.setColour (tileBg);
        g.fillRect (tile);
        const int iconScale = tileSide >= 44 ? 4 : 3;
        px::bitmap (g, iconFor (sl.fx), tile.getCentreX() - 4 * iconScale, tile.getCentreY() - 4 * iconScale, iconScale, tileInk);
        in.removeFromLeft (16);

        juce::String badge = txt ("Пусто");
        juce::Colour bBg = p.panel, bInk = p.inkDim;
        bool frameIt = false;
        const bool armedHere = v.pending == Action::record && v.pendingLayer == i;
        if (st == LayerState::rec) { badge = txt ("Запись"); bBg = p.velvet; bInk = p.onVelvet; }
        else if (st == LayerState::loop && v.breakOn) { badge = txt ("Брейк"); bBg = p.panel; bInk = p.brass; }
        else if (st == LayerState::loop) { badge = txt ("Петля"); bBg = p.neon; bInk = p.onNeon; }
        else if (armedHere) { badge = txt ("Ждёт долю"); bBg = p.panel; bInk = p.brass; frameIt = true; }
        auto b = in.removeFromRight (176).withSizeKeepingCentre (176, 32);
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
            const double done = std::fmod (v.beatPos - v.recFromBeat[(size_t) i] + total, total);
            note << txt ("пишется: такт ") << (int) (done / v.beatsPerBar) + 1 << txt (" из ") << v.bars;
            if (sl.fx.kind != fx::Kind::none)
                note << txt (" · обработка на ходу");
        }
        else if (st == LayerState::loop && v.fxState[(size_t) i] == 1) note = describe (sl.fx) + txt (" · догоняет");
        else if (st == LayerState::loop) note = describe (sl.fx);
        else note = describe (sl.fx);

        const bool twoLines = in.getHeight() >= 44;
        if (twoLines)
        {
            px::label (g, sl.name, in.removeFromTop (in.getHeight() / 2), 16.0f, st == LayerState::empty ? p.inkDim : p.ink,
                       juce::Justification::bottomLeft);
            px::text (g, note, in.withTrimmedTop (4), 14.0f, p.inkDim, juce::Justification::topLeft);
        }
        else
        {
            auto nameArea = in.removeFromLeft (juce::jmin (in.getWidth() / 2, 200));
            px::label (g, sl.name, nameArea, 16.0f, st == LayerState::empty ? p.inkDim : p.ink);
            px::text (g, note, in, 14.0f, p.inkDim);
        }
    }
}

void StageView::paintSetlist (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p)
{
    if (frame.setlist == nullptr)
        return;
    const auto& list = *frame.setlist;
    juce::String aside;
    aside << frame.songIndex + 1 << txt (" из ") << list.size();
    auto body = panel (g, r, txt ("Сет-лист"), aside, p);

    auto hints = body.removeFromBottom (96);
    body.removeFromBottom (8);
    px::text (g, txt ("← → песня · ↑ ↓ темп · [ ] такты\nM метроном · S сигналы · T тема\nP править сет-лист · ⌘, звук\nH обучение · I интро"),
              hints, 13.0f, p.inkDim, juce::Justification::bottomLeft, false, 4);

    const int rowH = 56, gap = 8;
    const int fit = juce::jmax (1, (body.getHeight() + gap) / (rowH + gap));
    const int first = juce::jlimit (0, juce::jmax (0, list.size() - fit), frame.songIndex - fit / 2);
    for (int i = first; i < juce::jmin (list.size(), first + fit); ++i)
    {
        auto row = body.removeFromTop (rowH);
        body.removeFromTop (gap);
        const auto& s = list[i];
        const bool current = i == frame.songIndex;
        const bool next = i == (frame.songIndex + 1) % juce::jmax (1, list.size()) && list.size() > 1;
        px::notched (g, row, 4, current ? p.panel : p.well);
        if (current)
        {
            g.setColour (p.neon);
            g.drawRect (row, 4);
        }
        auto in = row.reduced (8, 6);
        auto n = in.removeFromLeft (40).withSizeKeepingCentre (40, 40);
        g.setColour (current ? p.neon : next ? p.brass : p.panel);
        g.fillRect (n);
        px::label (g, juce::String (i + 1), n, 16.0f, current ? p.onNeon : next ? p.onBrass : p.inkDim, juce::Justification::centred);
        in.removeFromLeft (12);
        auto tag = in.removeFromRight (80);
        px::text (g, current ? txt ("ИГРАЕМ") : next ? txt ("СЛЕДОМ") : juce::String(), tag, 13.0f,
                  current ? p.neon : p.brass, juce::Justification::centredRight, true);
        px::text (g, s.title, in.removeFromTop (in.getHeight() / 2 + 2), 16.0f, p.ink, juce::Justification::bottomLeft, true);
        px::text (g, s.key + txt (" · ") + juce::String (juce::roundToInt (s.bpm)) + txt (" bpm · ") + juce::String (s.bars)
                     + txt (" т."), in, 13.0f, p.inkDim, juce::Justification::topLeft);
    }
}

void StageView::paintKey (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p)
{
    const auto& v = frame.v;
    const bool armed = v.pending != Action::none && v.running;
    const bool frameOn = ! armed || ((int) (beatClock * 2.0) % 2) == 0;
    px::notched (g, r, 8, p.wellLedge);
    auto face = r.withTrimmedBottom (4);
    px::notched (g, face, 8, p.panel);
    px::notchedFrame (g, face, frameOn ? p.brass : p.frame);

    auto in = face.reduced (28, 16);
    auto key = in.removeFromLeft (96);
    const int iconScale = in.getHeight() >= 80 ? 6 : 5;
    px::bitmap (g, sprites::iconSpace, key.getCentreX() - 4 * iconScale, key.getY(), iconScale, p.brass);
    px::text (g, txt ("ПРОБЕЛ"), key.withTrimmedTop (8 * iconScale), 14.0f, p.brass, juce::Justification::centredTop, true);
    in.removeFromLeft (24);

    auto holdArea = in.removeFromRight (176);
    px::text (g, frame.hold > 0.0 ? txt ("ДЕРЖИШЬ — НАЗАД") : txt ("ДЕРЖИ — НАЗАД"),
              holdArea.removeFromTop (holdArea.getHeight() / 2), 13.0f, p.inkDim, juce::Justification::bottomRight, true);
    holdArea.removeFromTop (8);
    const int on = (int) std::lround (frame.hold * 8.0);
    for (int i = 0; i < 8; ++i)
    {
        g.setColour (i < on ? p.brass : p.brick);
        g.fillRect (holdArea.getRight() - (8 - i) * 20 + 4, holdArea.getY(), 16, 16);
    }
    in.removeFromRight (16);

    const bool hinting = frame.hint.isNotEmpty();
    px::text (g, hinting ? frame.hint : armed ? txt ("ЖДЁТ ДОЛЮ") : txt ("ПО ПРОБЕЛУ"), in.removeFromTop (22), 14.0f,
              hinting || armed ? p.brass : p.inkDim, juce::Justification::centredLeft, true);
    px::text (g, frame.cue, in, in.getHeight() >= 56 ? 28.0f : 24.0f, p.ink, juce::Justification::centredLeft, true, 2);
}

void StageView::mouseUp (const juce::MouseEvent& e)
{
    const auto l = layout();
    const auto pt = e.getPosition();
    if (l.btnAudio.contains (pt) && onAudioSettings) onAudioSettings();
    else if (l.btnTheme.contains (pt) && onToggleTheme) onToggleTheme();
    else if (l.btnMetro.contains (pt) && onToggleMetronome) onToggleMetronome();
    else if (l.btnCues.contains (pt) && onToggleCues) onToggleCues();
    else if (l.setlistTitle.contains (pt) && onOpenSetlist) onOpenSetlist();
}
} // namespace tl
