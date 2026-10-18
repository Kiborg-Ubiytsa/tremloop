#include "EditorView.h"

namespace tl
{
namespace
{
    double nowSec() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }
    constexpr int kRowH = 56, kRowGap = 8, kLine = 40;

    juce::Rectangle<int> panelFrame (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title,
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

    juce::Rectangle<int> panelBody (juce::Rectangle<int> r) { return r.reduced (4).withTrimmedTop (40).reduced (16, 12); }

    /** Раскладка слева направо с переносом, как текст. */
    struct Flow
    {
        int x0, w, x, y, gap = 8;
        Flow (int left, int top, int width) : x0 (left), w (width), x (left), y (top) {}
        juce::Rectangle<int> take (int width, int h = kLine)
        {
            if (x > x0 && x + width > x0 + w)
                newline();
            juce::Rectangle<int> r (x, y, width, h);
            x += width + gap;
            return r;
        }
        void space (int px) { x += px; }
        void newline (int h = kLine) { x = x0; y += h + gap; }
    };

    int textWidth (const juce::String& s, float size, bool semibold)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (Theme::text (size, semibold), s, 0.0f, 0.0f);
        return ((int) std::ceil (ga.getBoundingBox (0, -1, true).getWidth()) + 3) / 4 * 4;
    }

    int buttonWidth (const juce::String& label) { return juce::jmax (48, label.length() * 16 + 24); }

    juce::String voiceNote (const fx::Params& f)
    {
        if (f.kind == fx::Kind::bass)
            return f.triangle ? txt ("Треугольник: чистый восьмибитный бас, ведёт за высотой тона домры.")
                              : txt ("Сдвиг: звук самой домры, опущенный вниз. Живее, но мутнее.");
        if (f.kind == fx::Kind::pompe)
            return txt ("Аккорд звучит первые 40 % доли, низ ниже среза убран — место басу.");
        return txt ("Слой звучит как сыграно: подголосок, риф, тема.");
    }
}

// ---------- список песен ----------

class EditorView::ListPane final : public juce::Component
{
public:
    explicit ListPane (EditorView& e) : ed (e) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

    int contentHeight() const { return juce::jmax (kRowH, ed.list.size() * (kRowH + kRowGap) - kRowGap); }

    void paint (juce::Graphics& g) override
    {
        const auto& p = ed.theme.palette();
        for (int i = 0; i < ed.list.size(); ++i)
        {
            juce::Rectangle<int> row (0, i * (kRowH + kRowGap), getWidth(), kRowH);
            const auto& s = ed.list[i];
            const bool current = i == ed.sel;
            px::notched (g, row, 4, current ? p.panel : p.well);
            if (current)
            {
                g.setColour (p.neon);
                g.drawRect (row, 4);
            }
            auto in = row.reduced (8, 6);
            auto n = in.removeFromLeft (40).withSizeKeepingCentre (40, 40);
            g.setColour (current ? p.neon : p.panel);
            g.fillRect (n);
            px::label (g, juce::String (i + 1), n, 16.0f, current ? p.onNeon : p.inkDim, juce::Justification::centred);
            in.removeFromLeft (12);
            px::text (g, s.title, in.removeFromTop (in.getHeight() / 2 + 2), 16.0f, p.ink, juce::Justification::bottomLeft, true);
            px::text (g, s.meta(), in, 13.0f, p.inkDim, juce::Justification::topLeft);
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        const int i = e.y / (kRowH + kRowGap);
        if (i >= 0 && i < ed.list.size() && e.y % (kRowH + kRowGap) < kRowH)
            ed.select (i);
    }

private:
    EditorView& ed;
};

// ---------- песня ----------

class EditorView::FormPane final : public juce::Component
{
public:
    explicit FormPane (EditorView& e) : ed (e) {}

    Song& song() { return ed.list.edit (ed.sel); }

    void focusTitle()
    {
        if (title != nullptr)
        {
            title->grabKeyboardFocus();
            title->selectAll();
        }
    }

    void rebuild()
    {
        removeAllChildren();
        owned.clear();
        layers.clear();
        const auto& p = ed.theme.palette();
        auto& s = song();

        auto field = [&] (const juce::String& text, int maxChars, std::function<void (const juce::String&)> set)
        {
            auto* t = new juce::TextEditor();
            owned.add (t);
            styleTextField (*t, p, maxChars);
            t->setText (text, false);
            t->onTextChange = [this, t, set] { set (t->getText()); ed.changed (false); };
            t->onReturnKey = [] { juce::Component::unfocusAllComponents(); };
            t->onEscapeKey = [] { juce::Component::unfocusAllComponents(); };
            addAndMakeVisible (t);
            return t;
        };
        auto button = [&] (const juce::String& label, const juce::String& tip, std::function<void()> click,
                           PixelButton::Style style = PixelButton::Style::plain)
        {
            auto* b = new PixelButton (ed.theme, label, tip, style);
            b->setOnWell (onCard);   // на карточке слоя кнопки светлее, чтобы не слиться с ней
            owned.add (b);
            b->onClick = std::move (click);
            addAndMakeVisible (b);
            return b;
        };
        auto choice = [&] (const juce::String& label, const juce::String& tip, bool on, std::function<void()> click)
        {
            auto* b = button (label, tip, std::move (click), PixelButton::Style::toggle);
            b->setToggleState (on, juce::dontSendNotification);
            return b;
        };

        title = field (s.title, 40, [this] (const juce::String& v) { song().title = v.trim().isEmpty() ? txt ("Без названия") : v; });
        key = field (s.key, 8, [this] (const juce::String& v) { song().key = v.trim(); });
        form = field (s.form, 40, [this] (const juce::String& v) { song().form = v.trim(); });

        auto stepper = [&] (const juce::String& minusTip, const juce::String& plusTip, std::function<void (int)> step, bool repeat)
        {
            auto* down = button ("-", minusTip, [step] { step (-1); });
            auto* up = button ("+", plusTip, [step] { step (1); });
            if (repeat) { down->setRepeatSpeed (400, 60); up->setRepeatSpeed (400, 60); }
            return std::make_pair (down, up);
        };
        bpm = stepper (txt ("Медленнее на 1 bpm, держи — быстро"), txt ("Быстрее на 1 bpm, держи — быстро"),
                       [this] (int d) { song().bpm = juce::jlimit (40.0, 320.0, (double) juce::roundToInt (song().bpm) + d); ed.changed (false); repaint(); },
                       true);
        beats = stepper (txt ("Меньше долей в такте"), txt ("Больше долей в такте"),
                         [this] (int d) { song().beats = juce::jlimit (2, 7, song().beats + d); ed.changed (false); repaint(); }, false);
        bars = stepper (txt ("Квадрат короче на такт"), txt ("Квадрат длиннее на такт"),
                        [this] (int d) { song().bars = juce::jlimit (1, 32, song().bars + d); ed.changed (false); repaint(); }, true);
        addLayer = button (txt ("+ Слой"), txt ("Добавить слой — до четырёх"), [this]
        {
            auto& sg = song();
            if (sg.layers.size() >= Engine::kLayers) return;
            SongLayer l;
            l.name = txt ("Слой ") + juce::String (sg.layers.size() + 1);
            sg.layers.add (l);
            ed.changed (false);
            ed.rebuildSoon();
        });
        addLayer->setDimmed (s.layers.size() >= Engine::kLayers);

        onCard = true;
        for (int i = 0; i < s.layers.size(); ++i)
        {
            LayerRow row;
            const auto& f = s.layers[i].fx;
            row.name = field (s.layers[i].name, 24, [this, i] (const juce::String& v)
            {
                song().layers.getReference (i).name = v.trim().isEmpty() ? txt ("Слой") : v;
            });
            auto setFx = [this, i] (std::function<void (fx::Params&)> f2)
            {
                return [this, i, f2]
                {
                    f2 (song().layers.getReference (i).fx);
                    ed.changed (false);
                    ed.rebuildSoon();   // раскладка карточки меняется — собрать заново
                };
            };
            row.kinds[0] = choice (txt ("Как есть"), txt ("Слой звучит как сыграно"), f.kind == fx::Kind::none,
                                   setFx ([] (fx::Params& x) { x.kind = fx::Kind::none; }));
            row.kinds[1] = choice (txt ("Бас"), txt ("Бас: на одну-две октавы вниз"), f.kind == fx::Kind::bass,
                                   setFx ([] (fx::Params& x) { x.kind = fx::Kind::bass; }));
            row.kinds[2] = choice (txt ("Помпа"), txt ("Помпа: аккорд на 2 и 4, низ срезан"), f.kind == fx::Kind::pompe,
                                   setFx ([] (fx::Params& x) { x.kind = fx::Kind::pompe; }));
            row.remove = button ("X", txt ("Убрать слой"), [this, i]
            {
                auto& sg = song();
                if (sg.layers.size() <= 1) return;
                sg.layers.remove (i);
                ed.changed (false);
                ed.rebuildSoon();
            });
            row.remove->setDimmed (s.layers.size() <= 1);
            if (f.kind == fx::Kind::bass)
            {
                row.a[0] = choice ("-1", txt ("На октаву ниже"), f.octave == -1, setFx ([] (fx::Params& x) { x.octave = -1; }));
                row.a[1] = choice ("-2", txt ("На две октавы ниже"), f.octave != -1, setFx ([] (fx::Params& x) { x.octave = -2; }));
                row.b[0] = choice (txt ("Треугольник"), txt ("Чистый восьмибитный бас по высоте тона"), f.triangle,
                                   setFx ([] (fx::Params& x) { x.triangle = true; }));
                row.b[1] = choice (txt ("Сдвиг"), txt ("Честный сдвиг звука домры"), ! f.triangle,
                                   setFx ([] (fx::Params& x) { x.triangle = false; }));
            }
            else if (f.kind == fx::Kind::pompe)
            {
                row.a[0] = choice (txt ("На 2 и 4"), txt ("Аккорд на 2-й и 4-й доле — ла помп"), f.chop24,
                                   setFx ([] (fx::Params& x) { x.chop24 = true; }));
                row.a[1] = choice (txt ("Каждую"), txt ("Аккорд на каждой доле"), ! f.chop24,
                                   setFx ([] (fx::Params& x) { x.chop24 = false; }));
                auto hp = stepper (txt ("Срез ниже на 10 Гц"), txt ("Срез выше на 10 Гц"), [this, i] (int d)
                {
                    auto& x = song().layers.getReference (i).fx;
                    x.highpassHz = (float) juce::jlimit (40, 600, juce::roundToInt (x.highpassHz) + d * 10);
                    ed.changed (false);
                    repaint();
                }, true);
                row.hpDown = hp.first;
                row.hpUp = hp.second;
            }
            layers.push_back (row);
        }
        onCard = false;
        layoutFor (getWidth());
    }

    /** Расставить всё под ширину; возвращает нужную высоту. */
    int layoutFor (int W)
    {
        texts.clear();
        cards.clear();
        if (W <= 0 || title == nullptr)
            return 0;
        auto label = [this] (juce::Rectangle<int> r, const juce::String& t) { texts.push_back ({ r, t, Text::label, -1 }); };
        int y = 0;

        label ({ 0, y, W, 20 }, txt ("Название"));
        y += 24;
        title->setBounds (0, y, W, kLine);
        y += kLine + 16;

        const int keyW = 160;
        label ({ 0, y, keyW, 20 }, txt ("Тональность"));
        label ({ keyW + 16, y, W - keyW - 16, 20 }, txt ("Форма"));
        y += 24;
        key->setBounds (0, y, keyW, kLine);
        form->setBounds (keyW + 16, y, W - keyW - 16, kLine);
        y += kLine + 16;

        // темп, размер, такты — три счётчика в ряд, на узком — друг под другом
        const int colW = 48 + 112 + 48;
        const int perRow = juce::jmax (1, (W + 24) / (colW + 24));
        const char* names[] = { "Темп, bpm", "Размер", "Такты в квадрате" };
        std::pair<PixelButton*, PixelButton*> steps[] = { bpm, beats, bars };
        for (int c = 0; c < 3; ++c)
        {
            const int col = c % perRow, rowN = c / perRow;
            const int x = col * (colW + 24), yy = y + rowN * (24 + kLine + 16);
            label ({ x, yy, colW + 24, 20 }, txt (names[c]));
            steps[c].first->setBounds (x, yy + 24, 48, kLine);
            texts.push_back ({ { x + 48, yy + 24, 112, kLine - 4 }, {}, Text::value, c });
            steps[c].second->setBounds (x + 48 + 112, yy + 24, 48, kLine);
        }
        y += ((3 + perRow - 1) / perRow) * (24 + kLine + 16) + 8;

        // слои
        texts.push_back ({ { 0, y, W - 160, kLine }, txt ("Слои"), Text::heading, -1 });
        addLayer->setBounds (W - buttonWidth (txt ("+ Слой")), y, buttonWidth (txt ("+ Слой")), kLine);
        y += kLine + 4;
        texts.push_back ({ { 0, y, W, 20 }, txt ("Пишутся по порядку: первый тап после отсчёта — первый слой."), Text::note, -1 });
        y += 32;

        for (size_t i = 0; i < layers.size(); ++i)
        {
            auto& row = layers[i];
            const auto& f = song().layers[(int) i].fx;
            const int cardTop = y;
            const int inner = W - 24;
            Flow fl (12, y + 12, inner - 56);
            const auto tile = fl.take (40);
            texts.push_back ({ tile, juce::String ((int) i + 1), Text::tile, -1 });
            row.name->setBounds (fl.take (juce::jlimit (140, 260, inner - 56 - 48 - 336 - 24)));
            row.remove->setBounds (W - 12 - 48, y + 12, 48, kLine);
            for (auto* b : row.kinds)
                b->setBounds (fl.take (buttonWidth (b->getButtonText())));
            fl.newline();
            if (f.kind == fx::Kind::bass)
            {
                label (fl.take (textWidth (txt ("ОКТАВА"), 13.0f, true)), txt ("Октава"));
                row.a[0]->setBounds (fl.take (64));
                row.a[1]->setBounds (fl.take (64));
                fl.space (16);
                label (fl.take (textWidth (txt ("ГОЛОС"), 13.0f, true)), txt ("Голос"));
                row.b[0]->setBounds (fl.take (buttonWidth (txt ("Треугольник"))));
                row.b[1]->setBounds (fl.take (buttonWidth (txt ("Сдвиг"))));
                fl.newline();
            }
            else if (f.kind == fx::Kind::pompe)
            {
                label (fl.take (textWidth (txt ("ЧОП"), 13.0f, true)), txt ("Чоп"));
                row.a[0]->setBounds (fl.take (buttonWidth (txt ("На 2 и 4"))));
                row.a[1]->setBounds (fl.take (buttonWidth (txt ("Каждую"))));
                fl.space (16);
                label (fl.take (textWidth (txt ("СРЕЗ"), 13.0f, true)), txt ("Срез"));
                row.hpDown->setBounds (fl.take (48));
                texts.push_back ({ fl.take (96).withTrimmedBottom (4), {}, Text::value, 10 + (int) i });
                row.hpUp->setBounds (fl.take (48));
                fl.newline();
            }
            texts.push_back ({ { 12, fl.y, inner, 20 }, voiceNote (f), Text::note, -1 });
            const int cardBottom = fl.y + 20 + 12;
            cards.push_back ({ 0, cardTop, W, cardBottom - cardTop });
            y = cardBottom + 12;
        }
        return y;
    }

    void resized() override { layoutFor (getWidth()); }
    int contentHeight() { return layoutFor (getWidth()); }

    void paint (juce::Graphics& g) override
    {
        const auto& p = ed.theme.palette();
        for (const auto& c : cards)
            px::notched (g, c, 4, p.well);
        const auto& s = song();
        for (const auto& t : texts)
        {
            switch (t.style)
            {
                case Text::label:
                    px::text (g, upper (t.text), t.r, 13.0f, p.inkDim, juce::Justification::centredLeft, true);
                    break;
                case Text::heading:
                    px::label (g, t.text, t.r, 16.0f, p.ink, juce::Justification::centredLeft);
                    break;
                case Text::note:
                    px::text (g, t.text, t.r, 13.0f, p.inkDim, juce::Justification::centredLeft);
                    break;
                case Text::tile:
                    g.setColour (p.panel);
                    g.fillRect (t.r);
                    px::label (g, t.text, t.r, 16.0f, p.inkDim, juce::Justification::centred);
                    break;
                case Text::value:
                {
                    juce::String v;
                    if (t.slot == 0) v = juce::String (juce::roundToInt (s.bpm));
                    else if (t.slot == 1) v = juce::String (s.beats) + "/4";
                    else if (t.slot == 2) v = juce::String (s.bars);
                    else if (t.slot >= 10 && t.slot - 10 < s.layers.size())
                        v = juce::String (juce::roundToInt (s.layers[t.slot - 10].fx.highpassHz)) + txt (" ГЦ");
                    px::label (g, v, t.r, 16.0f, p.ink, juce::Justification::centred);
                    break;
                }
            }
        }
    }

private:
    struct Text
    {
        enum Style { label, heading, note, tile, value };
        juce::Rectangle<int> r;
        juce::String text;
        Style style;
        int slot;
    };
    struct LayerRow
    {
        juce::TextEditor* name = nullptr;
        PixelButton* kinds[3] {};
        PixelButton* remove = nullptr;
        PixelButton* a[2] {};
        PixelButton* b[2] {};
        PixelButton* hpDown = nullptr;
        PixelButton* hpUp = nullptr;
    };

    EditorView& ed;
    juce::OwnedArray<juce::Component> owned;
    juce::TextEditor* title = nullptr;
    juce::TextEditor* key = nullptr;
    juce::TextEditor* form = nullptr;
    std::pair<PixelButton*, PixelButton*> bpm {}, beats {}, bars {};
    PixelButton* addLayer = nullptr;
    std::vector<LayerRow> layers;
    std::vector<Text> texts;
    std::vector<juce::Rectangle<int>> cards;
    bool onCard = false;
};

// ---------- экран ----------

EditorView::EditorView (Theme& t, Setlist& s, int selected)
    : theme (t), list (s), sel (juce::jlimit (0, juce::jmax (0, s.size() - 1), selected)),
      btnDone (t, txt ("Готово"), txt ("Вернуться на сцену — Esc"), PixelButton::Style::primary),
      btnFile (t, txt ("Файл"), txt ("Открыть setlist.json в текстовом редакторе")),
      btnAdd (t, txt ("+ Песня"), txt ("Новая песня после выбранной")),
      btnCopy (t, txt ("Копия"), txt ("Копия выбранной песни")),
      btnUp (t, {}, txt ("Песню выше")),
      btnDown (t, {}, txt ("Песню ниже")),
      btnDelete (t, txt ("Удалить"), txt ("Удалить песню — нажми два раза"))
{
    setOpaque (true);
    btnUp.setIcon (&sprites::iconUp);
    btnDown.setIcon (&sprites::iconDown);
    listPane = std::make_unique<ListPane> (*this);
    formPane = std::make_unique<FormPane> (*this);
    listView.setViewedComponent (listPane.get(), false);
    formView.setViewedComponent (formPane.get(), false);
    for (auto* v : { &listView, &formView })
    {
        v->setScrollBarsShown (true, false);
        v->setWantsKeyboardFocus (false);
        addAndMakeVisible (v);
    }
    for (auto* b : { &btnDone, &btnFile, &btnAdd, &btnCopy, &btnUp, &btnDown, &btnDelete })
        addAndMakeVisible (b);

    btnDone.onClick = [this] { if (onClose) onClose (sel); };
    btnFile.onClick = [this] { if (onOpenFile) onOpenFile(); };
    btnAdd.onClick = [this]
    {
        sel = list.add (Setlist::blank(), sel + 1);
        changed (true);
        select (sel);
        formPane->focusTitle();
    };
    btnCopy.onClick = [this]
    {
        auto c = list[sel];
        c.title = c.title + txt (" (копия)");
        sel = list.add (c, sel + 1);
        changed (true);
        select (sel);
    };
    btnUp.onClick = [this]
    {
        if (sel <= 0) return;
        list.move (sel, sel - 1);
        --sel;
        changed (true);
        select (sel);
    };
    btnDown.onClick = [this]
    {
        if (sel >= list.size() - 1) return;
        list.move (sel, sel + 1);
        ++sel;
        changed (true);
        select (sel);
    };
    btnDelete.onClick = [this]
    {
        if (list.size() <= 1) return;
        if (deleteArmedAt < 0.0 || nowSec() - deleteArmedAt > 3.0)
        {
            deleteArmedAt = nowSec();   // первое нажатие — «точно?», второе за 3 с — удалить
            btnDelete.setLabel (txt ("Точно?"));
            btnDelete.setHot (true);
            startTimerHz (10);
            return;
        }
        list.remove (sel);
        sel = juce::jmin (sel, list.size() - 1);
        deleteArmedAt = -1.0;
        timerCallback();
        changed (true);
        select (sel);
    };
    select (sel);
}

EditorView::~EditorView()
{
    listView.setViewedComponent (nullptr, false);
    formView.setViewedComponent (nullptr, false);
}

void EditorView::timerCallback()
{
    if (deleteArmedAt < 0.0 || nowSec() - deleteArmedAt > 3.0)
    {
        deleteArmedAt = -1.0;
        btnDelete.setLabel (txt ("Удалить"));
        btnDelete.setHot (false);
        stopTimer();
    }
}

void EditorView::refresh()
{
    sel = juce::jlimit (0, juce::jmax (0, list.size() - 1), sel);
    select (sel);
}

void EditorView::select (int index)
{
    const int next = juce::jlimit (0, juce::jmax (0, list.size() - 1), index);
    const bool same = next == sel;
    sel = next;
    unfocusAllComponents();
    const auto keep = same ? formView.getViewPosition() : juce::Point<int>();
    formPane->setSize (juce::jmax (1, formView.getMaximumVisibleWidth()), 10);
    formPane->rebuild();
    formPane->setSize (formPane->getWidth(), formPane->contentHeight());
    formView.setViewPosition (keep);
    listPane->setSize (juce::jmax (1, listView.getMaximumVisibleWidth()), listPane->contentHeight());
    // выбранная песня — в поле зрения
    const int top = sel * (kRowH + kRowGap);
    const auto pos = listView.getViewPosition();
    if (top < pos.y) listView.setViewPosition (0, top);
    else if (top + kRowH > pos.y + listView.getHeight()) listView.setViewPosition (0, top + kRowH - listView.getHeight());
    btnUp.setDimmed (sel <= 0);
    btnDown.setDimmed (sel >= list.size() - 1);
    btnDelete.setDimmed (list.size() <= 1);
    listPane->repaint();
    repaint();
}

void EditorView::rebuildSoon()
{
    juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<EditorView> (this)]
    {
        if (safe != nullptr) safe->select (safe->sel);
    });
}

void EditorView::changed (bool structural)
{
    list.save();
    if (onChanged) onChanged (sel, structural);
    listPane->repaint();
    repaint();
}

void EditorView::resized()
{
    const int W = getWidth(), H = getHeight();
    const bool compact = H < 900;
    const int m = compact ? 24 : 32, gap = compact ? 16 : 24;
    auto r = getLocalBounds().reduced (m);
    header = r.removeFromTop (64);
    r.removeFromTop (gap);
    auto h = header;
    btnDone.setBounds (h.removeFromRight (160).withSizeKeepingCentre (160, 44));
    h.removeFromRight (8);
    btnFile.setBounds (h.removeFromRight (104).withSizeKeepingCentre (104, 44));

    leftPanel = r.removeFromLeft (W >= 1400 ? 416 : 352);
    r.removeFromLeft (gap);
    rightPanel = r;

    auto lb = panelBody (leftPanel);
    auto buttons = lb.removeFromBottom (44 + 8 + 44);
    lb.removeFromBottom (12);
    listView.setBounds (lb);
    auto row1 = buttons.removeFromTop (44);
    btnAdd.setBounds (row1.removeFromLeft (buttonWidth (txt ("+ Песня"))));
    row1.removeFromLeft (8);
    btnCopy.setBounds (row1.removeFromLeft (buttonWidth (txt ("Копия"))));
    buttons.removeFromTop (8);
    auto row2 = buttons;
    btnUp.setBounds (row2.removeFromLeft (56));
    row2.removeFromLeft (8);
    btnDown.setBounds (row2.removeFromLeft (56));
    row2.removeFromLeft (8);
    btnDelete.setBounds (row2.removeFromLeft (buttonWidth (txt ("Удалить"))));

    formView.setBounds (panelBody (rightPanel));
    select (sel);
}

void EditorView::paint (juce::Graphics& g)
{
    const auto& p = theme.palette();
    g.fillAll (p.bg);
    auto h = header;
    px::bitmap (g, sprites::mark, h.getX(), h.getY() + 8, 3, p.brass);
    h.removeFromLeft (48 + 20);
    px::label (g, txt ("Редактор"), h.removeFromTop (40), 32.0f, p.ink);
    px::text (g, txt ("Сохраняется само, сразу. Пробел здесь печатает пробел, на сцене — снова ведёт песню."), h, 14.0f,
              p.inkDim);
    juce::String aside;
    aside << list.size() << txt (" в сет-листе");
    panelFrame (g, leftPanel, txt ("Песни"), aside, p);
    panelFrame (g, rightPanel, txt ("Песня ") + juce::String (sel + 1), list[sel].meta(), p);
}
} // namespace tl
