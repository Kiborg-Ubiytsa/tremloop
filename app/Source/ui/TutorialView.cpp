#include "TutorialView.h"

#include <cmath>
#include <iterator>

namespace tl
{
namespace
{
    constexpr int bayer4[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    constexpr double kCharsPerSecond = 45.0;
    constexpr int kMaxWidth = 960, kPortraitW = 128, kPortraitH = 168, kPad = 24;

    double nowSec() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }
    int snap4 (int v) { return (v / 4) * 4; }
    int ceil4 (int v) { return ((v + 3) / 4) * 4; }

    juce::Font textFont() { return Theme::text (22.0f); }

    /** Плитка 16×16 px: шахматка Байера 4×4 из клеток по 4 px, плотность level/16 — для затемнения без прозрачности. */
    juce::Image ditherTile (int level, juce::Colour c)
    {
        juce::Image img (juce::Image::ARGB, 16, 16, true);
        juce::Graphics g (img);
        g.setColour (c);
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x)
                if (bayer4[y][x] < level)
                    g.fillRect (x * 4, y * 4, 4, 4);
        return img;
    }

    juce::Point<int> ember (const sprites::Bitmap& b)
    {
        for (int y = 0; y < b.h; ++y)
            for (int x = 0; x < b.w; ++x)
                if (b.rows[y][x] == 'E') return { x, y };
        return { -1, -1 };
    }

    juce::String footerFor (bool last) { return last ? txt ("Пробел — на сцену") : txt ("Пробел — дальше"); }
}

// Голос — как в брендбуке: на «ты», коротко, без восклицательных знаков.
const TutorialView::Step TutorialView::steps[] = {
    { "Привет, я Джанго. Расскажу, как тут всё устроено. Управление — одна клавиша, пробел: "
      "жми его ногой, руки заняты домрой.",
      Target::none, Wait::next, &sprites::djangoIdle0, &sprites::djangoIdle1, false },
    { "Короткое нажатие — следующая реплика. Что она сделает, написано на клавише. Нажми пробел.",
      Target::key, Wait::tap, &sprites::djangoLook, &sprites::djangoIdle1, false },
    { "Если держать пробел, пока не заполнится полоска, — шаг назад: отменить запись, снять реплику "
      "или последний слой. Подержи.",
      Target::key, Wait::hold, &sprites::djangoIdle0, &sprites::djangoIdle1, true },
    { "Реплика срабатывает на сильную долю. Пока она ждёт, рамка мигает, а я оборачиваюсь к тебе. "
      "Во время песни я бегу по тактам квадрата.",
      Target::now, Wait::next, &sprites::djangoLook, &sprites::djangoIdle1, false },
    { "Первое нажатие — такт отсчёта, следом запись первого слоя. Квадрат кончился — слой замкнулся "
      "и звучит по кругу. Следующее нажатие — следующий слой.",
      Target::layers, Wait::next, &sprites::djangoStrum0, &sprites::djangoStrum1, false },
    { "Бас и помпу я обрабатываю прямо во время записи, так что слой сразу звучит как надо.",
      Target::layers, Wait::next, &sprites::djangoStrum0, &sprites::djangoStrum1, false },
    { "Когда все слои записаны, нажатие даёт брейк на такт, следующее — финал. Потом — следующая песня.",
      Target::key, Wait::next, &sprites::djangoBow, &sprites::djangoIdle0, false },
    { "Справа сет-лист. Нажми на песню, чтобы её выбрать; если песня уже идёт, я переспрошу. "
      "«Править» открывает редактор.",
      Target::setlist, Wait::next, &sprites::djangoIdle0, &sprites::djangoIdle1, false },
    { "Сверху метроном, сигналы, тема и звук. В «Звуке» решаешь, слышно ли домру через программу: "
      "если интерфейс сам отдаёт её в наушники, не надо — будет двоиться. Перед выступлением проверь, "
      "что полоска «Вход» двигается, когда играешь.",
      Target::header, Wait::next, &sprites::djangoLook, &sprites::djangoIdle1, false },
    { "А когда ничего не играет, нажми на меня — побегаем.",
      Target::now, Wait::next, &sprites::djangoStrum0, &sprites::djangoStrum1, false },
};
const int TutorialView::numSteps = (int) std::size (TutorialView::steps);

TutorialView::TutorialView (Theme& th, std::function<juce::Rectangle<int> (Target)> targetRect)
    : theme (th), rect (std::move (targetRect)),
      btnSkip (th, "X", txt ("Пропустить обучение · Esc"))
{
    addAndMakeVisible (btnSkip);
    btnSkip.onClick = [this] { stopTimer(); if (onFinished) onFinished(); };
    setOpaque (false);
    setWantsKeyboardFocus (false);
    openedAt = nowSec();
    go (0);
    startTimerHz (60);
}

void TutorialView::go (int i)
{
    if (i >= numSteps)
    {
        stopTimer();
        if (onFinished) onFinished();
        return;
    }
    index = juce::jlimit (0, numSteps - 1, i);
    stepAt = nowSec();
    typedOut = false;
    lastBlip = 0;
    laidIndex = -1;
    repaint();
}

int TutorialView::revealed() const
{
    const int n = glyphs.getNumGlyphs();
    if (typedOut) return n;
    return juce::jlimit (0, n, (int) ((nowSec() - stepAt) * kCharsPerSecond));
}

void TutorialView::tap()
{
    layout();
    const auto& s = steps[index];
    if (s.wait == Wait::tap)
    {
        cheerAt = nowSec();
        if (onSound) onSound (Sound::tapOk);
        go (index + 1);
        return;
    }
    if (typing())
    {
        typedOut = true;   // тап посреди фразы — показать её целиком
        repaint();
        return;
    }
    if (s.wait == Wait::hold)
    {
        shakeAt = nowSec();   // здесь нужен не тап
        if (onSound) onSound (Sound::wrong);
        return;
    }
    go (index + 1);
}

void TutorialView::hold()
{
    const auto& s = steps[index];
    if (s.wait == Wait::hold)
    {
        cheerAt = nowSec();
        if (onSound) onSound (Sound::holdOk);
        go (index + 1);
        return;
    }
    if (s.wait == Wait::tap)
    {
        shakeAt = nowSec();
        if (onSound) onSound (Sound::wrong);
        return;
    }
    if (index > 0)
        go (index - 1);
}

void TutorialView::mouseDown (const juce::MouseEvent&)
{
    mouseDownAt = nowSec();
    mouseHoldFired = false;
}

void TutorialView::mouseUp (const juce::MouseEvent&)
{
    mouseDownAt = -1.0;
    if (! mouseHoldFired)
        tap();
}

void TutorialView::timerCallback()
{
    layout();
    if (mouseDownAt > 0.0 && ! mouseHoldFired && nowSec() - mouseDownAt >= 0.8)
    {
        mouseHoldFired = true;
        hold();
    }
    // голос: слог на каждые три буквы, тон чередуется
    const int r = revealed();
    for (; lastBlip < r; ++lastBlip)
    {
        if (glyphs.getGlyph (lastBlip).isWhitespace())
            continue;
        if (syllable++ % 3 == 0 && onSound)
            onSound ((syllable / 3) % 2 ? Sound::blipHigh : Sound::blipLow);
    }
    repaint();
}

void TutorialView::layout()
{
    if (laidIndex == index && laidW == getWidth() && laidH == getHeight())
        return;
    laidIndex = index;
    laidW = getWidth();
    laidH = getHeight();

    const auto& s = steps[index];
    const auto area = getLocalBounds().reduced (32);
    const auto target = s.target == Target::none || ! rect ? juce::Rectangle<int>() : rect (s.target);
    spot = target.isEmpty() ? juce::Rectangle<int>() : target.expanded (8);

    // где окно: в большем свободном месте над или под подсветкой, а если там тесно — сбоку
    constexpr int estimate = 240, gap = 16;
    const int above = spot.isEmpty() ? 0 : spot.getY() - gap - area.getY();
    const int below = spot.isEmpty() ? 0 : area.getBottom() - spot.getBottom() - gap;
    const int left = spot.isEmpty() ? 0 : spot.getX() - gap - area.getX();
    const int right = spot.isEmpty() ? 0 : area.getRight() - spot.getRight() - gap;
    const bool side = ! spot.isEmpty() && juce::jmax (above, below) < estimate;
    const int width = snap4 (juce::jmin (kMaxWidth, side ? juce::jmax (left, right) : area.getWidth()));

    const int textW = width - 2 * kPad - kPortraitW - kPad;
    const auto font = textFont();
    glyphs.clear();
    glyphs.addJustifiedText (font, txt (s.text), 0.0f, font.getAscent(), (float) textW, juce::Justification::left, 6.0f);
    textHeight = ceil4 ((int) std::ceil (glyphs.getBoundingBox (0, -1, true).getBottom()));
    const int height = 2 * kPad + juce::jmax (kPortraitH, 32 + 12 + textHeight + 16 + 32);

    juce::Rectangle<int> d (width, height);
    if (spot.isEmpty())
        d.setCentre (area.getCentre());
    else if (side)
    {
        const int x = left >= right ? area.getX() + (left - width) / 2 : spot.getRight() + gap + (right - width) / 2;
        d.setPosition (x, area.getCentreY() - height / 2);
    }
    else
    {
        const int y = below >= above ? spot.getBottom() + gap : spot.getY() - gap - height;
        d.setPosition (area.getCentreX() - width / 2, y);
    }
    dialog = d.withPosition (snap4 (d.getX()), snap4 (d.getY()));
    const auto in = dialog.reduced (kPad);
    btnSkip.setBounds (in.getRight() - 32, in.getY(), 32, 32);   // маленькая и в углу: случайно не нажмёшь
    btnSkip.setVisible (index < numSteps - 1);
}

void TutorialView::paint (juce::Graphics& g)
{
    layout();
    const auto& p = theme.palette();
    const auto& s = steps[index];
    const double now = nowSec();
    const bool blinkOn = ((int) (now * 2.0) % 2) == 0;

    // сцена притушена шахматкой; появление — за 4 кадра, как смена экрана
    {
        const int level = 2 * juce::jlimit (1, 4, 1 + (int) ((now - openedAt) * 60.0));
        juce::Graphics::ScopedSaveState save (g);
        if (! spot.isEmpty())
            g.excludeClipRegion (spot);
        g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
        g.setFillType (juce::FillType (ditherTile (level, p.bg), juce::AffineTransform()));
        g.fillRect (getLocalBounds());
    }
    if (! spot.isEmpty() && (s.wait == Wait::next || blinkOn))
        px::notchedFrame (g, spot, p.brass);   // ждём действия — рамка мигает, как на взводе

    // окно диалога
    auto d = dialog;
    if (now - shakeAt < 0.3)
        d.translate (((int) ((now - shakeAt) * 30.0) % 2) ? 8 : -8, 0);
    px::notched (g, d, 8, p.frame);
    px::notched (g, d.reduced (4), 8, p.panel);
    auto in = d.reduced (kPad);

    // портрет: Джанго говорит, пока печатается фраза; удачное нажатие — прыжок
    auto box = in.removeFromLeft (kPortraitW).withHeight (kPortraitH);
    px::notched (g, box, 4, p.well);
    g.setColour (p.brick);
    g.fillRect (box.getX() + 4, box.getBottom() - 16, box.getWidth() - 8, 12);
    const bool cheer = now - cheerAt < 0.5;
    const bool talking = typing() && ((int) ((now - stepAt) / 0.16) % 2) == 1;
    const auto& pose = cheer ? sprites::djangoJump : talking ? *s.b : *s.a;
    constexpr int S = 5;
    const int sx = box.getCentreX() - 8 * S, sy = box.getBottom() - 16 - 24 * S - (cheer ? 2 * S : 0);
    px::sprite (g, pose, sx, sy, S, p, s.flip);
    if (const auto e = ember (pose); e.x >= 0 && ! cheer)
    {
        g.setColour (p.djSmoke);
        const int ex = sx + (s.flip ? (15 - e.x) : e.x) * S, ey = sy + e.y * S;
        for (int k = 0; k < 3; ++k)
        {
            const double age = std::fmod (now + k * 0.4, 1.2);
            const int dy = (int) (age * 6.0) * 4, dx = (int) (age * 2.0) * 4 * (s.flip ? -1 : 1);
            if (ey - 8 - dy > box.getY() + 4)
                g.fillRect (ex + dx + (s.flip ? -4 : 4), ey - 8 - dy, 4, 4);
        }
    }
    in.removeFromLeft (kPad);

    auto nameRow = in.removeFromTop (32);
    px::label (g, txt ("Джанго"), nameRow, 16.0f, p.brass);
    px::label (g, juce::String (index + 1) + "/" + juce::String (numSteps), nameRow.withTrimmedRight (32 + 16), 16.0f,
               p.inkDim, juce::Justification::centredRight);
    in.removeFromTop (12);
    auto footer = in.removeFromBottom (32);
    in.removeFromBottom (16);

    // фраза печатается по букве; раскладка посчитана для целой фразы, поэтому слова не прыгают по строкам
    {
        auto part = glyphs;
        const int r = revealed();
        if (r < part.getNumGlyphs())
            part.removeRangeOfGlyphs (r, -1);
        g.setColour (p.ink);
        part.draw (g, juce::AffineTransform::translation ((float) in.getX(), (float) in.getY()));
    }

    // подвал: что нажать
    juce::String hint;
    bool urgent = false;
    if (s.wait == Wait::tap) { hint = txt ("Нажми пробел"); urgent = true; }
    else if (s.wait == Wait::hold) { hint = txt ("Держи пробел"); urgent = true; }
    else hint = footerFor (index == numSteps - 1);
    if (! urgent || blinkOn)
    {
        // клавиша и что она сделает — крупно, латунью
        px::bitmap (g, sprites::iconSpace, footer.getX(), footer.getCentreY() - 12, 3, p.brass);
        px::label (g, hint, footer.withTrimmedLeft (24 + 16), 16.0f, p.brass, juce::Justification::centredLeft);
    }

    // ▼ — фраза кончилась, можно дальше
    if (s.wait == Wait::next && ! typing() && blinkOn)
    {
        g.setColour (p.brass);
        const int x = footer.getRight() - 16, y = footer.getCentreY() - 4;
        g.fillRect (x, y, 16, 4);
        g.fillRect (x + 4, y + 4, 8, 4);
    }
}
} // namespace tl
