#include "DjangoStage.h"

#include <cmath>

namespace tl
{
namespace
{
    const sprites::Bitmap* pose (const char* name)
    {
        using namespace sprites;
        const juce::String n (name);
        if (n == "idle0") return &djangoIdle0;
        if (n == "idle1") return &djangoIdle1;
        if (n == "run0") return &djangoRun0;
        if (n == "run1") return &djangoRun1;
        if (n == "run2") return &djangoRun2;
        if (n == "jump") return &djangoJump;
        if (n == "strum0") return &djangoStrum0;
        if (n == "strum1") return &djangoStrum1;
        if (n == "look") return &djangoLook;
        if (n == "bow") return &djangoBow;
        return &djangoBonk;
    }

    // где огонёк сигареты в кадре (буква E), или -1
    juce::Point<int> ember (const sprites::Bitmap& b)
    {
        for (int y = 0; y < b.h; ++y)
            for (int x = 0; x < b.w; ++x)
                if (b.rows[y][x] == 'E')
                    return { x, y };
        return { -1, -1 };
    }

    constexpr const char* note8[] = { "...####.", "...#..##", "...#....", "...#....",
                                      "...#....", ".###....", "####....", ".##....." };
    constexpr const char* runFrames[] = { "run0", "run1", "run2" };
    constexpr int smokeCurl[][2] = { { 16, 9 }, { 17, 8 }, { 17, 7 }, { 16, 6 }, { 16, 5 }, { 17, 4 } };
}

void DjangoStage::fire (React r, double len)
{
    react = r;
    reactAt = absBeats;
    reactLen = len;
}

void DjangoStage::burst (int colour, int n)
{
    for (int i = 0; i < n; ++i)
        notes.push_back ({ 22 + i * 5, absBeats + i * 0.25, colour });
}

juce::Point<int> DjangoStage::homeTopLeft (juce::Rectangle<int> area, int s)
{
    const int H = area.getHeight() / s;
    return { area.getX() + (2 + 4) * s, area.getY() + (H - 6 - 23) * s };
}

void DjangoStage::update (const Engine::View& v, double now)
{
    const double dt = lastNow > 0.0 ? juce::jlimit (0.0, 0.1, now - lastNow) : 0.0;
    lastNow = now;
    absBeats += dt * v.bpm / 60.0;
    prev = hasPrev ? view : v;
    view = v;
    hasPrev = true;

    for (size_t i = 0; i < (size_t) Engine::kLayers; ++i)
    {
        const auto was = prev.layers[i], is = v.layers[i];
        if (was == is)
            continue;
        if (is == LayerState::rec)
        {
            fire (React::rec, 2.0);
            jumpAt = absBeats; jumpLen = 2.0; jumpH = 12;
        }
        else if (was == LayerState::rec && is == LayerState::loop)
        {
            fire (React::closed, 1.0);
            burst (2, 3);
        }
        else if (is == LayerState::empty)
        {
            fire (React::undo, 1.0);
            undoFlash = absBeats;
        }
    }
    if (v.breakOn && ! prev.breakOn)
        fire (React::brk, v.beatsPerBar);
    if (v.executedSeq != lastExec)
    {
        lastExec = v.executedSeq;
        if (v.executed == Action::finale)
        {
            fire (React::fin, 4.0);   // кланяется, пока петля гаснет, и ещё чуть-чуть
            burst (2, 3);
        }
    }

    const bool playing = v.running && ! v.countIn;
    const int bar = playing ? (int) std::floor (v.beatPos / v.beatsPerBar) : -1;
    if (playing && bar != lastBar)
    {
        const bool busy = react == React::rec || react == React::brk;
        if (! busy)
        {
            jumpAt = absBeats; jumpLen = 1.0; jumpH = 6;   // по высоте сцены ограничим при рисовании
        }
        bool recording = false;
        for (auto s : v.layers) recording = recording || s == LayerState::rec;
        notes.push_back ({ 22, absBeats, recording ? 1 : 0 });
    }
    lastBar = bar;

    if (react != React::none && absBeats - reactAt >= reactLen)
        react = React::none;
}

void DjangoStage::paint (juce::Graphics& g, juce::Rectangle<int> area, const tokens::Palette& p, int s)
{
    const auto& v = view;
    const int W = area.getWidth() / s, H = area.getHeight() / s;
    const int ox = area.getX(), oy = area.getY();
    auto fill = [&] (juce::Colour c, int x, int y, int w, int h)
    {
        if (w <= 0 || h <= 0) return;
        g.setColour (c);
        g.fillRect (ox + x * s, oy + y * s, w * s, h * s);
    };

    const bool playing = v.running && ! v.countIn;
    const int bars = juce::jmax (1, v.bars);
    const double total = (double) bars * v.beatsPerBar;
    const int tileH = 6, ground = H - tileH, L = 2, R = W - 2, span = R - L;
    const int head = L + (int) std::lround ((playing ? v.beatPos / total : 0.0) * span);

    bool anyLoop = false;
    int recLayer = -1;
    for (int i = 0; i < Engine::kLayers; ++i)
    {
        anyLoop = anyLoop || v.layers[(size_t) i] == LayerState::loop;
        if (v.layers[(size_t) i] == LayerState::rec) recLayer = i;
    }

    // такты квадрата — кирпичная кладка под ногами
    for (int i = 0; i < bars; ++i)
    {
        const int x0 = L + (int) std::lround ((double) i * span / bars);
        const int x1 = L + (int) std::lround ((double) (i + 1) * span / bars) - 1;
        fill (p.brick, x0, ground, x1 - x0, tileH);
        fill (anyLoop ? p.neon : p.frame, x0, ground, x1 - x0, 1);
        // кладка: шов посередине и вертикальные швы вразбежку — цветом фона панели
        const int mid = ground + tileH / 2;
        fill (p.panel, x0, mid, x1 - x0, 1);
        for (int jx = x0 + 3; jx < x1; jx += 6) fill (p.panel, jx, ground + 1, 1, mid - ground - 1);
        for (int jx = x0 + 6; jx < x1; jx += 6) fill (p.panel, jx, mid + 1, 1, H - mid - 1);
        if (recLayer >= 0 && playing)
        {
            const int from = L + (int) std::lround (v.recFromBeat[(size_t) recLayer] / total * span);
            auto paintSeg = [&] (int a, int b)
            {
                a = juce::jmax (a, x0); b = juce::jmin (b, x1);
                if (b > a) { fill (p.velvet, a, ground, b - a, tileH); fill (p.velvetLedge, a, ground + tileH - 1, b - a, 1); }
            };
            if (head >= from) paintSeg (from, head);
            else { paintSeg (from, R); paintSeg (L, head); }
        }
        if (absBeats - undoFlash < 1.0 && ! reduce)
            for (int yy = ground + 1; yy < H; ++yy)
                for (int xx = x0 + ((yy + (int) (absBeats * 8)) % 2); xx < x1; xx += 2)
                    fill (p.velvet, xx, yy, 1, 1);
    }

    // поза
    const double t = absBeats - reactAt;
    const double jf = (absBeats - jumpAt) / jumpLen;
    int air = 0;
    const int headroom = juce::jmax (0, ground - 23 - 1);
    if (playing && react != React::brk && jf >= 0.0 && jf < 1.0 && ! reduce)
        air = (int) std::lround (juce::jmin (jumpH, headroom) * 4.0 * jf * (1.0 - jf));
    const char* name = "idle0";
    bool flip = false;
    if (react == React::fin || (v.finaleOn && ! reduce)) name = "bow";
    else if (react == React::brk) name = ((int) (t * 4) % 2) ? "strum1" : "strum0";
    else if (react == React::closed) name = ((int) (t * 6) % 2) ? "strum1" : "strum0";
    else if (react == React::undo) { flip = true; name = reduce ? "idle0" : runFrames[(int) (t * 6) % 3]; }
    else if (react == React::error) name = "bonk";
    else if (air > 0) name = "jump";
    else if (playing) name = reduce ? "idle0" : runFrames[(int) (absBeats * 3) % 3];
    else if (v.pending != Action::none || v.countIn) name = "look";
    else name = ((int) absBeats % 2) ? "idle1" : "idle0";
    const auto& b = *pose (name);

    const int shake = react == React::error && ! reduce ? (((int) (t * 12) % 2) ? 1 : -1) : 0;
    const int x = (playing ? head - 8 : L + 4) + shake;
    const int y = ground - 23 - air;

    // луч прожектора в брейке — дизеринг 25 %
    if (react == React::brk)
        for (int ry = 0; ry < ground; ry += 2)
        {
            const int half = 3 + (int) (ry * 0.4);
            for (int rx = x + 8 - half + (ry % 4 ? 1 : 0); rx < x + 8 + half; rx += 2)
                fill (p.ink, rx, ry, 1, 1);
        }

    if (hidden)
        return;
    px::sprite (g, b, ox + x * s, oy + y * s, s, p, flip);

    // дым: клубы живут в мире сцены и тянутся шлейфом
    const auto em = ember (b);
    if (em.x >= 0 && ! reduce && absBeats - lastPuff >= 0.5)
    {
        lastPuff = absBeats;
        puffs.push_back ({ flip ? x + 15 - em.x - 1 : x + em.x + 1, y + em.y - 1, absBeats, flip ? -1 : 1 });
    }
    std::vector<Puff> alive;
    for (const auto& pu : puffs)
    {
        const double a = absBeats - pu.born;
        if (a > 1.5) continue;
        alive.push_back (pu);
        const int px0 = pu.x + pu.dir * (int) (a * 2), py0 = pu.y - (int) (a * 8);
        if (a < 0.5) fill (p.djSmoke, px0, py0, 1, 1);
        else if (a < 1.0) { fill (p.djSmoke, px0, py0, 1, 1); fill (p.djSmoke, px0 + 1, py0 - 1, 1, 1); }
        else { fill (p.djSmoke, px0 - 1, py0, 1, 1); fill (p.djSmoke, px0 + 1, py0, 1, 1); fill (p.djSmoke, px0, py0 - 2, 1, 1); }
    }
    puffs.swap (alive);
    if (em.x >= 0 && reduce)
        for (const auto& c : smokeCurl)
            fill (p.djSmoke, flip ? x + 15 - c[0] : x + c[0], y + c[1] + em.y - 10, 1, 1);

    // ноты вылетают из гитары
    std::vector<Note> keep;
    for (const auto& n : notes)
    {
        const double a = absBeats - n.born;
        if (a < 0) { keep.push_back (n); continue; }
        if (a > 1.0 || reduce) continue;
        keep.push_back (n);
        const auto c = n.colour == 0 ? p.neon : n.colour == 1 ? p.velvet : p.brass;
        const int nx = x + n.dx, ny = y + 10 - (int) (a * 12);
        for (int q = 0; q < 8; ++q)
            for (int w = 0; w < 8; ++w)
                if (note8[q][w] == '#') fill (c, nx + w, ny + q, 1, 1);
    }
    notes.swap (keep);

    // звёздочки после ошибки
    if (react == React::error && ! reduce)
        px::stars (g, ox + (x + 8) * s, oy + (y + 1) * s, s, t / 3.0, p.brass);

    // «!» — нажатие принято, ждём долю
    if (v.pending != Action::none && v.running && (reduce || ((int) (absBeats * 2) % 2) == 0))
    {
        const int bx = x + 16, by = juce::jmax (0, y);
        fill (p.brass, bx, by, 5, 9);
        fill (p.onBrass, bx + 2, by + 2, 1, 4);
        fill (p.onBrass, bx + 2, by + 7, 1, 1);
    }
}
} // namespace tl
