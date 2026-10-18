#include "IntroView.h"

#include <cmath>

namespace tl
{
namespace
{
    constexpr int bayer4[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    constexpr const char* note8[] = { "...####.", "...#..##", "...#....", "...#....",
                                      "...#....", ".###....", "####....", ".##....." };

    double nowSec() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }

    juce::Point<int> ember (const sprites::Bitmap& b)
    {
        for (int y = 0; y < b.h; ++y)
            for (int x = 0; x < b.w; ++x)
                if (b.rows[y][x] == 'E') return { x, y };
        return { -1, -1 };
    }

    void note (juce::Graphics& g, int x, int y, int s, juce::Colour c)
    {
        g.setColour (c);
        for (int q = 0; q < 8; ++q)
            for (int w = 0; w < 8; ++w)
                if (note8[q][w] == '#') g.fillRect (x + w * s, y + q * s, s, s);
    }

    void bricks (juce::Graphics& g, int y, int width, int s, const tokens::Palette& p)
    {
        const int h = 4 * s, brick = 12 * s;
        g.setColour (p.brick);
        g.fillRect (0, y, width, h);
        g.setColour (p.frame);
        g.fillRect (0, y, width, s);
        g.setColour (p.bg);
        g.fillRect (0, y + 2 * s, width, s / 2 > 0 ? s / 2 : 1);
        for (int x = 0; x < width; x += brick)
        {
            g.fillRect (x, y + s, juce::jmax (1, s / 2), s);
            g.fillRect (x + brick / 2, y + 2 * s, juce::jmax (1, s / 2), 2 * s);
        }
    }

    // клубы дыма от огонька: детерминированно от времени, чтобы не хранить состояние
    void smoke (juce::Graphics& g, juce::Point<int> e, int s, double t, juce::Colour c)
    {
        g.setColour (c);
        for (int k = 0; k < 6; ++k)
        {
            const double age = std::fmod (t + k * 0.25, 1.5);
            const int dx = (int) (age * 2.0), dy = (int) (age * 8.0);
            const int x = e.x + (1 + dx) * s, y = e.y - (1 + dy) * s;
            if (age < 0.5) g.fillRect (x, y, s, s);
            else if (age < 1.0) { g.fillRect (x, y, s, s); g.fillRect (x + s, y - s, s, s); }
            else { g.fillRect (x - s, y, s, s); g.fillRect (x + s, y, s, s); g.fillRect (x, y - 2 * s, s, s); }
        }
    }
}

IntroView::IntroView (Theme& th, std::function<juce::Point<int>()> homeTopLeft)
    : theme (th), home (std::move (homeTopLeft))
{
    setOpaque (false);
    setWantsKeyboardFocus (false);
    startTimerHz (60);
}

void IntroView::begin (double now)
{
    if (started) return;
    started = true;
    t0 = now;
}

double IntroView::time() const
{
    return started ? nowSec() - t0 + skipShift : 0.0;
}

void IntroView::skip()
{
    if (! started) begin (nowSec());
    const double t = time();
    if (t < jumpAt) skipShift += jumpAt - t;
}

void IntroView::setMusic (double seconds, const juce::String& text)
{
    jumpAt = juce::jlimit (2.6, 120.0, seconds);
    landAt = jumpAt + 0.8;
    endAt = jumpAt + 1.15;
    caption = text;
}

void IntroView::timerCallback()
{
    repaint();
    if (started && ! finished && time() >= endAt)
    {
        finished = true;
        stopTimer();
        if (onFinished) onFinished();
    }
}

void IntroView::paint (juce::Graphics& g)
{
    const auto& p = theme.palette();
    const int W = getWidth(), H = getHeight();
    const double t = time();

    // фон: до прыжка сплошной, во время прыжка растворяется дизерингом и открывает сцену
    const double dissolve = juce::jlimit (0.0, 1.0, (t - jumpAt) / 0.45);
    if (dissolve <= 0.0)
        g.fillAll (p.bg);
    else if (dissolve < 1.0)
    {
        const int cell = 16, cols = W / cell + 1, rows = H / cell + 1;
        if (mask.getWidth() != cols || mask.getHeight() != rows)
            mask = juce::Image (juce::Image::ARGB, cols, rows, true);
        for (int y = 0; y < rows; ++y)
            for (int x = 0; x < cols; ++x)
                mask.setPixelAt (x, y, (bayer4[y % 4][x % 4] + 0.5) / 16.0 >= dissolve ? p.bg : juce::Colours::transparentBlack);
        g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
        g.drawImage (mask, 0, 0, cols * cell, rows * cell, 0, 0, cols, rows);
    }
    if (! started)
        return;

    const int S = juce::jlimit (4, 10, (int) (H * 0.26 / 24.0));
    const int floorY = (int) (H * 0.70);
    const int cx = W / 2;
    const int standX = cx - 8 * S, standY = floorY - 23 * S;

    if (t < jumpAt)
    {
        // вордмарк проявляется по порядку Байера
        const auto& wm = sprites::wordmark;
        const int ws = juce::jlimit (4, 12, (int) (W * 0.5 / wm.w));
        const int wx = cx - wm.w * ws / 2, wy = (int) (H * 0.13);
        const double reveal = juce::jlimit (0.0, 1.0, t / 1.0) * 16.0;
        g.setColour (p.brass);
        for (int y = 0; y < wm.h; ++y)
            for (int x = 0; x < wm.w; ++x)
                if (wm.rows[y][x] == '#' && bayer4[y % 4][x % 4] < reveal)
                    g.fillRect (wx + x * ws, wy + y * ws, ws, ws);
        if (t > 1.0)
            px::text (g, txt ("ЛУПЕР ДЛЯ ЭЛЕКТРОДОМРЫ"), { 0, wy + wm.h * ws + 16, W, 28 }, 18.0f, p.inkDim,
                      juce::Justification::centred, true);

        // луч прожектора — дизеринг 25 %
        if (t > 0.5)
        {
            g.setColour (p.ink.withAlpha (1.0f));
            const int top = wy + wm.h * ws + 60;
            for (int ry = 0, row = 0; top + ry < floorY; ry += S, ++row)
            {
                const int half = (int) (3 + row * 0.35) * S;
                for (int rx = -half; rx < half; rx += S * 2)
                    if (row % 2 == 0) g.fillRect (cx + rx + ((row / 2) % 2) * S, top + ry, S / 2 + 1, S / 2 + 1);
            }
        }

        bricks (g, floorY, W, juce::jmax (2, S / 2), p);

        // Джанго выходит слева и играет под джингл
        if (t >= 0.7)
        {
            const double walk = juce::jlimit (0.0, 1.0, (t - 0.7) / 1.4);
            const int x = (int) std::lround (-16 * S + walk * (standX + 16 * S));
            const sprites::Bitmap* runs[] = { &sprites::djangoRun0, &sprites::djangoRun1, &sprites::djangoRun2 };
            const sprites::Bitmap* b = walk < 1.0 ? runs[(int) (t * 10) % 3]
                                                  : ((int) (t * 6) % 2) ? &sprites::djangoStrum1 : &sprites::djangoStrum0;
            px::sprite (g, *b, x, standY, S, p);
            const auto e = ember (*b);
            if (e.x >= 0) smoke (g, { x + e.x * S, standY + e.y * S }, juce::jmax (2, S / 2), t, p.djSmoke);

            if (walk >= 1.0)
                for (int k = 0; k < 4; ++k)
                {
                    const double age = std::fmod (t - 2.1 + k * 0.33, 1.32);
                    if (age < 0.0 || age > 1.0) continue;
                    const int ns = juce::jmax (2, S / 2);
                    note (g, x + 18 * S + k * 3 * ns, standY + 6 * S - (int) (age * 30 * ns), ns, k % 2 ? p.neon : p.brass);
                }
        }

        if (t > 2.4 && ((int) (t * 2.5) % 2) == 0)
            px::label (g, txt ("Вставьте домру"), { 0, floorY + 4 * S + 24, W, 40 }, 32.0f, p.brass, juce::Justification::centred);
        if (t > 1.0 && caption.isNotEmpty())
            px::text (g, caption, { 0, H - 56, W, 24 }, 14.0f, p.inkDim, juce::Justification::centred);
        return;
    }

    // прыжок на своё место: дуга, масштаб ступеньками
    const auto target = home ? home() : juce::Point<int> (64, 64);
    const double f = juce::jlimit (0.0, 1.0, (t - jumpAt) / (landAt - jumpAt));
    const int s = f < 0.35 ? S : f < 0.7 ? juce::jmax (4, (S + 4) / 2) : 4;
    const double arc = H * 0.22;
    const int x = (int) std::lround (standX + (target.x - standX) * f);
    const int y = (int) std::lround (standY + (target.y - standY) * f - arc * 4.0 * f * (1.0 - f));
    if (t < landAt)
        px::sprite (g, f < 0.9 ? sprites::djangoJump : sprites::djangoIdle1, x, y, s, p);
    else
    {
        px::sprite (g, sprites::djangoIdle0, target.x, target.y, 4, p);
        const int d = (int) ((t - landAt) * 40.0);   // пыль при приземлении
        g.setColour (p.inkDim);
        for (int k = 0; k < 3; ++k)
        {
            g.fillRect (target.x - 8 - d - k * 8, target.y + 88 - k * 4, 4, 4);
            g.fillRect (target.x + 68 + d + k * 8, target.y + 88 - k * 4, 4, 4);
        }
    }
}

// ---------- конец сета ----------

SetEndView::SetEndView (Theme& th) : theme (th), t0 (nowSec())
{
    setOpaque (true);
    startTimerHz (30);
}

void SetEndView::paint (juce::Graphics& g)
{
    const auto& p = theme.palette();
    const int W = getWidth(), H = getHeight();
    const double t = nowSec() - t0;
    g.fillAll (p.bg);
    const int S = juce::jlimit (4, 10, (int) (H * 0.24 / 24.0));
    const int floorY = (int) (H * 0.66);

    px::label (g, txt ("Сет пройден"), { 0, (int) (H * 0.14), W, 64 }, W >= 1000 ? 48.0f : 32.0f, p.brass, juce::Justification::centred);
    bricks (g, floorY, W, juce::jmax (2, S / 2), p);

    const double cycle = std::fmod (t, 2.4);
    const auto& b = cycle < 0.6 ? sprites::djangoIdle0 : cycle < 1.8 ? sprites::djangoBow : sprites::djangoIdle1;
    const int x = W / 2 - 8 * S, y = floorY - 23 * S;
    px::sprite (g, b, x, y, S, p);
    for (int k = 0; k < 3; ++k)
    {
        const double age = std::fmod (t + k * 0.45, 1.35);
        const int ns = juce::jmax (2, S / 2);
        note (g, x - 8 * S + k * 12 * S, y - (int) (age * 24 * ns), ns, k % 2 ? p.neon : p.brass);
    }
    px::label (g, txt ("Поклон"), { 0, floorY + 4 * S + 24, W, 40 }, 32.0f, p.ink, juce::Justification::centred);
    px::text (g, txt ("Пробел — снова с первой песни"), { 0, H - 72, W, 24 }, 16.0f, p.inkDim, juce::Justification::centred, true);
}
} // namespace tl
