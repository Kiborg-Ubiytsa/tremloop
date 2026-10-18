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

    constexpr int kRowH = 56, kRowGap = 8;
}

StageView::StageView (Theme& t)
    : theme (t),
      btnMetro (t, txt ("Метроном"), txt ("Метроном — клавиша M"), PixelButton::Style::toggle),
      btnCues (t, txt ("Сигналы"), txt ("Сигналы реплик — клавиша S"), PixelButton::Style::toggle),
      btnTheme (t, txt ("Тема"), txt ("Клуб или репетиция — клавиша T")),
      btnAudio (t, txt ("Звук"), txt ("Звуковая карта, вход, буфер — ⌘,")),
      btnHelp (t, "?", txt ("Обучение: Джанго расскажет, как играть — клавиша H")),
      btnEdit (t, txt ("Править"), txt ("Редактор сет-листа и песен — клавиша P")),
      btnPrev (t, {}, txt ("Предыдущая песня — ←")),
      btnNext (t, {}, txt ("Следующая песня — →")),
      btnTempoDown (t, "-", txt ("Темп медленнее на 5 — ↓")),
      btnTempoUp (t, "+", txt ("Темп быстрее на 5 — ↑")),
      btnBarsDown (t, "-", txt ("Квадрат короче на такт — [")),
      btnBarsUp (t, "+", txt ("Квадрат длиннее на такт — ]")),
      btnRestartSong (t, txt ("Песню"), txt ("Песню с начала: стоп, слои пустые")),
      btnRestartSet (t, txt ("Сет"), txt ("Сет заново: с первой песни, отметки «сыграно» стираются")),
      btnBack (t, txt ("Назад"), txt ("Назад — то же, что держать пробел 0,8 с"))
{
    btnPrev.setIcon (&sprites::iconPlay, true);
    btnNext.setIcon (&sprites::iconPlay);
    for (auto* b : { &btnMetro, &btnCues, &btnTheme, &btnAudio, &btnHelp, &btnEdit, &btnPrev, &btnNext, &btnTempoDown,
                     &btnTempoUp, &btnBarsDown, &btnBarsUp, &btnRestartSong, &btnRestartSet, &btnBack })
        addAndMakeVisible (b);

    auto call = [] (const std::function<void()>& f) { if (f) f(); };
    btnMetro.onClick = [this, call] { call (onToggleMetronome); };
    btnCues.onClick = [this, call] { call (onToggleCues); };
    btnTheme.onClick = [this, call] { call (onToggleTheme); };
    btnAudio.onClick = [this, call] { call (onAudioSettings); };
    btnHelp.onClick = [this, call] { call (onHelp); };
    btnEdit.onClick = [this, call] { call (onEdit); };
    btnBack.onClick = [this, call] { call (onBack); };
    btnRestartSong.onClick = [this, call] { call (onRestartSong); };
    btnRestartSet.onClick = [this, call] { call (onRestartSet); };
    btnPrev.onClick = [this] { if (onStepSong) onStepSong (-1); };
    btnNext.onClick = [this] { if (onStepSong) onStepSong (1); };
    btnTempoDown.onClick = [this] { if (onEditSong) onEditSong (-5.0, 0); };
    btnTempoUp.onClick = [this] { if (onEditSong) onEditSong (5.0, 0); };
    btnBarsDown.onClick = [this] { if (onEditSong) onEditSong (0.0, -1); };
    btnBarsUp.onClick = [this] { if (onEditSong) onEditSong (0.0, 1); };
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

    const bool running = f.v.running;
    btnMetro.setToggleState (f.v.metronome, juce::dontSendNotification);
    btnCues.setToggleState (f.v.cueSounds, juce::dontSendNotification);
    for (auto* b : { &btnTempoDown, &btnTempoUp, &btnBarsDown, &btnBarsUp, &btnEdit, &btnHelp })
        b->setDimmed (running);   // на ходу — шахматкой; нажатие объяснит, почему нельзя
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
    r.removeFromRight (l.gap);

    const int nowH = juce::jlimit (176, 240, (int) std::lround (r.getHeight() * 0.42));
    l.now = r.removeFromTop (nowH);
    r.removeFromTop (l.gap);
    l.layers = r;

    auto in = l.now.reduced (24, 20);
    l.counter = in.removeFromLeft (208);
    in.removeFromLeft (24);
    l.dj = in;

    // шапка: справа налево — кнопки, вход, слева знак и название
    auto h = l.header;
    auto take = [&h] (int w) { auto b = h.removeFromRight (w).withSizeKeepingCentre (w, 44); h.removeFromRight (8); return b; };
    l.btnHelp = take (56);
    l.btnAudio = take (96);
    l.btnTheme = take (96);
    l.btnCues = take (144);
    l.btnMetro = take (160);
    h.removeFromRight (16);
    l.meter = h.removeFromRight (W >= 1300 ? 200 : 140);
    h.removeFromRight (16);
    l.mark = juce::Rectangle<int> (h.getX(), h.getY() + 8, 48, 48);
    l.title = h;

    // сет-лист: заголовок с кнопкой «Править», песни, внизу — управление песней
    auto s = l.setlist.reduced (4);
    l.setlistBar = s.removeFromTop (36);
    l.btnEdit = juce::Rectangle<int> (l.setlistBar.getRight() - 4 - 128, l.setlistBar.getY() + 2, 128, 32);
    s.removeFromTop (4);
    auto body = s.reduced (16, 12);
    const int rowH = l.compact ? 36 : 40, rowGap = l.compact ? 4 : 8;
    l.song = body.removeFromBottom (4 * rowH + 3 * rowGap);
    body.removeFromBottom (12);
    l.rows = body;
    auto sr = l.song;
    for (int i = 0; i < 4; ++i)
    {
        l.songRows[i] = sr.removeFromTop (rowH);
        sr.removeFromTop (rowGap);
    }

    // клавиша-пробел: справа «Назад» и полоска удержания
    l.keyFace = l.key.withTrimmedBottom (4);
    auto k = l.keyFace.reduced (28, 16);
    auto right = k.removeFromRight (176);
    const int bh = l.compact ? 36 : 40;
    auto stack = right.withSizeKeepingCentre (176, bh + 8 + 16);
    l.btnBack = stack.removeFromTop (bh);
    stack.removeFromTop (8);
    l.holdBar = stack;
    return l;
}

void StageView::resized()
{
    const auto l = layout();
    btnMetro.setBounds (l.btnMetro);
    btnCues.setBounds (l.btnCues);
    btnTheme.setBounds (l.btnTheme);
    btnAudio.setBounds (l.btnAudio);
    btnHelp.setBounds (l.btnHelp);
    btnEdit.setBounds (l.btnEdit);
    btnBack.setBounds (l.btnBack);

    const int bh = l.songRows[0].getHeight();
    auto r0 = l.songRows[0];
    btnNext.setBounds (r0.removeFromRight (56));
    r0.removeFromRight (8);
    btnPrev.setBounds (r0.removeFromRight (56));
    auto r1 = l.songRows[1];
    btnTempoUp.setBounds (r1.removeFromRight (48));
    r1.removeFromRight (80);
    btnTempoDown.setBounds (r1.removeFromRight (48));
    auto r2 = l.songRows[2];
    btnBarsUp.setBounds (r2.removeFromRight (48));
    r2.removeFromRight (80);
    btnBarsDown.setBounds (r2.removeFromRight (48));
    auto r3 = l.songRows[3];
    btnRestartSet.setBounds (r3.removeFromRight (88));
    r3.removeFromRight (8);
    btnRestartSong.setBounds (r3.removeFromRight (112));
    juce::ignoreUnused (bh);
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
        case Area::song:    return l.song.expanded (8);
        case Area::key:     return l.key;
    }
    return {};
}

juce::Point<int> StageView::djangoHome() const
{
    return DjangoStage::homeTopLeft (layout().dj, 4);
}

int StageView::firstVisibleRow (const Layout& l) const
{
    const int n = frame.setlist != nullptr ? frame.setlist->size() : 0;
    const int fit = juce::jmax (1, (l.rows.getHeight() + kRowGap) / (kRowH + kRowGap));
    return juce::jlimit (0, juce::jmax (0, n - fit), frame.songIndex - fit / 2);
}

StageView::Spot StageView::spotAt (juce::Point<int> pt, int* row) const
{
    const auto l = layout();
    if (l.mark.contains (pt)) return Spot::mark;
    if (l.rows.contains (pt) && frame.setlist != nullptr)
    {
        const int i = firstVisibleRow (l) + (pt.y - l.rows.getY()) / (kRowH + kRowGap);
        const int within = (pt.y - l.rows.getY()) % (kRowH + kRowGap);
        if (i < frame.setlist->size() && within < kRowH)
        {
            if (row != nullptr) *row = i;
            return Spot::row;
        }
    }
    if (l.keyFace.contains (pt) && ! l.btnBack.contains (pt)) return Spot::key;
    if (l.dj.contains (pt) && ! frame.v.running) return Spot::django;
    return Spot::none;
}

void StageView::mouseUp (const juce::MouseEvent& e)
{
    if (e.mouseWasDraggedSinceMouseDown())
        return;
    int row = -1;
    switch (spotAt (e.getPosition(), &row))
    {
        case Spot::mark:   if (onIntro) onIntro(); break;
        case Spot::row:    if (onPickSong) onPickSong (row); break;
        case Spot::key:    if (onTap) onTap(); break;
        case Spot::django: if (onDjango) onDjango(); break;
        case Spot::none:   break;
    }
}

void StageView::mouseMove (const juce::MouseEvent& e)
{
    setMouseCursor (spotAt (e.getPosition()) != Spot::none ? juce::MouseCursor::PointingHandCursor
                                                           : juce::MouseCursor::NormalCursor);
}

juce::String StageView::getTooltip()
{
    switch (spotAt (getMouseXYRelative()))
    {
        case Spot::mark:   return txt ("Интро ещё раз — клавиша I");
        case Spot::row:    return txt ("Выбрать песню. Во время игры спросит «точно?»");
        case Spot::key:    return txt ("Тап мышью — то же, что пробел");
        case Spot::django: return txt ("Сыграть с Джанго в «Бегом на джем»");
        case Spot::none:   break;
    }
    return {};
}

void StageView::paint (juce::Graphics& g)
{
    const auto& p = theme.palette();
    g.fillAll (p.bg);
    const auto l = layout();
    paintHeader (g, l, p);
    paintNow (g, l, p);
    paintLayers (g, l.layers, p);
    paintSetlist (g, l, p);
    paintSong (g, l, p);
    paintKey (g, l, p);
}

void StageView::paintHeader (juce::Graphics& g, const Layout& l, const tokens::Palette& p)
{
    auto t = l.title;
    px::bitmap (g, sprites::mark, l.mark.getX(), l.mark.getY(), 3, p.brass);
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
    if (! v.running)
        px::text (g, txt ("ТКНИ В ДЖАНГО — ИГРА"), l.dj.withHeight (20), 13.0f, p.inkDim, juce::Justification::topRight, true);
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

void StageView::paintSetlist (juce::Graphics& g, const Layout& l, const tokens::Palette& p)
{
    if (frame.setlist == nullptr)
        return;
    const auto& list = *frame.setlist;
    int done = 0;
    if (frame.played != nullptr)
        for (bool b : *frame.played) done += b ? 1 : 0;
    panel (g, l.setlist, txt ("Сет-лист"), {}, p);
    // между заголовком и «Править»: сколько песен и сколько сыграно — сколько влезет
    auto asideArea = l.setlistBar.withTrimmedRight (128 + 16).withTrimmedLeft (12 + 8 * 16 + 12);
    juce::String full, mid, small;
    full << frame.songIndex + 1 << txt (" из ") << list.size();
    if (done > 0) full << txt (" · сыграно ") << done;
    mid << frame.songIndex + 1 << txt (" из ") << list.size();
    small << frame.songIndex + 1 << "/" << list.size();
    juce::GlyphArrangement ga;
    ga.addLineOfText (Theme::text (14.0f, true), full, 0.0f, 0.0f);
    juce::String aside = ga.getBoundingBox (0, -1, true).getWidth() <= (float) asideArea.getWidth() ? full : mid;
    if (aside == mid && mid.length() * 9 > asideArea.getWidth()) aside = small;
    px::text (g, aside, asideArea, 14.0f, p.inkDim, juce::Justification::centredRight, true);

    auto body = l.rows;
    const int fit = juce::jmax (1, (body.getHeight() + kRowGap) / (kRowH + kRowGap));
    const int first = firstVisibleRow (l);
    for (int i = first; i < juce::jmin (list.size(), first + fit); ++i)
    {
        auto row = body.removeFromTop (kRowH);
        body.removeFromTop (kRowGap);
        const auto& s = list[i];
        const bool current = i == frame.songIndex;
        const bool played = frame.played != nullptr && i < (int) frame.played->size() && (*frame.played)[(size_t) i];
        const bool next = ! played && i == (frame.songIndex + 1) % juce::jmax (1, list.size()) && list.size() > 1;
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
        auto tag = in.removeFromRight (88);
        const auto tagText = current ? txt ("ИГРАЕМ") : played ? txt ("СЫГРАНО") : next ? txt ("СЛЕДОМ") : juce::String();
        px::text (g, tagText, tag, 13.0f, current ? p.neon : played ? p.inkDim : p.brass, juce::Justification::centredRight, true);
        px::text (g, s.title, in.removeFromTop (in.getHeight() / 2 + 2), 16.0f, played && ! current ? p.inkDim : p.ink,
                  juce::Justification::bottomLeft, true);
        px::text (g, s.key + txt (" · ") + juce::String (juce::roundToInt (s.bpm)) + txt (" bpm · ") + juce::String (s.bars)
                     + txt (" т."), in, 13.0f, p.inkDim, juce::Justification::topLeft);
    }
}

void StageView::paintSong (juce::Graphics& g, const Layout& l, const tokens::Palette& p)
{
    const auto& s = song();
    const char* labels[] = { "Песня · ← →", "Темп · ↑ ↓", "Такты · [ ]", "С начала" };
    for (int i = 0; i < 4; ++i)
        px::text (g, txt (labels[i]), l.songRows[i], 14.0f, p.inkDim, juce::Justification::centredLeft);
    auto value = [&] (int row, const juce::String& text)
    {
        auto r = l.songRows[row];
        r.removeFromRight (48);
        px::label (g, text, r.removeFromRight (80).withTrimmedBottom (4), 16.0f, frame.v.running ? p.inkDim : p.ink,
                   juce::Justification::centred);
    };
    value (1, juce::String (juce::roundToInt (s.bpm)));
    value (2, juce::String (s.bars));
}

void StageView::paintKey (juce::Graphics& g, const Layout& l, const tokens::Palette& p)
{
    const auto& v = frame.v;
    const bool armed = v.pending != Action::none && v.running;
    const bool frameOn = ! armed || ((int) (beatClock * 2.0) % 2) == 0;
    px::notched (g, l.key, 8, p.wellLedge);
    const auto face = l.keyFace;
    px::notched (g, face, 8, p.panel);
    px::notchedFrame (g, face, frameOn ? p.brass : p.frame);

    auto in = face.reduced (28, 16);
    auto key = in.removeFromLeft (96);
    const int iconScale = in.getHeight() >= 80 ? 6 : 5;
    px::bitmap (g, sprites::iconSpace, key.getCentreX() - 4 * iconScale, key.getY(), iconScale, p.brass);
    px::text (g, txt ("ПРОБЕЛ"), key.withTrimmedTop (8 * iconScale), 14.0f, p.brass, juce::Justification::centredTop, true);
    in.removeFromLeft (24);
    in.removeFromRight (176 + 16);

    // полоска удержания: восемь сегментов под «Назад»
    const int on = (int) std::lround (frame.hold * 8.0);
    const int seg = (l.holdBar.getWidth() - 7 * 4) / 8;
    for (int i = 0; i < 8; ++i)
    {
        g.setColour (i < on ? p.brass : p.brick);
        g.fillRect (l.holdBar.getX() + i * (seg + 4), l.holdBar.getY(), seg, l.holdBar.getHeight());
    }

    const bool hinting = frame.hint.isNotEmpty();
    px::text (g, hinting ? frame.hint : armed ? txt ("ЖДЁТ ДОЛЮ") : txt ("ПО ПРОБЕЛУ ИЛИ КЛИКУ"), in.removeFromTop (22), 14.0f,
              hinting || armed ? p.brass : p.inkDim, juce::Justification::centredLeft, true);
    px::text (g, frame.cue, in, in.getHeight() >= 56 ? 28.0f : 24.0f, p.ink, juce::Justification::centredLeft, true, 2);
}
} // namespace tl
