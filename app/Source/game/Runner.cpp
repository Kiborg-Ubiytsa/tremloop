#include "Runner.h"

#include <algorithm>
#include <cmath>

namespace tl::game
{
Shape shape (Kind k) noexcept
{
    switch (k)
    {
        case Kind::stand:     return { 10.0f, 15.0f, 0.0f, true, false, 0.0f };
        case Kind::amp:       return { 12.0f, 10.0f, 0.0f, true, false, 0.0f };
        case Kind::domraCase: return { 18.0f, 7.0f, 0.0f, true, false, 0.0f };
        case Kind::mic:       return { 7.0f, 19.0f, 0.0f, true, false, 110.0f };
        case Kind::ampPair:   return { 24.0f, 10.0f, 0.0f, true, false, 120.0f };
        case Kind::ampStack:  return { 12.0f, 20.0f, 0.0f, true, false, 150.0f };
        case Kind::discLow:   return { 9.0f, 9.0f, 3.0f, true, false, 105.0f };
        case Kind::discMid:   return { 9.0f, 9.0f, 14.0f, false, true, 125.0f };
        case Kind::discHigh:  return { 9.0f, 9.0f, 26.0f, false, true, 140.0f };
        case Kind::count:     break;
    }
    return { 10.0f, 10.0f, 0.0f, true, false, 0.0f };
}

// Хитбокс препятствия на пиксель уже рисунка по краям и сверху: задел — не считается.
bool Runner::hits (const Thing& t, float py, bool duck) noexcept
{
    const auto s = shape (t.kind);
    const float ax0 = kPlayerX + kHitX0, ax1 = kPlayerX + kHitX1;
    const float ay0 = py + kHitY0, ay1 = py + (duck ? kDuckY1 : kHitY1);
    const float bx0 = t.x + 1.0f, bx1 = t.x + s.w - 1.0f, by0 = s.y, by1 = s.y + s.h - 1.0f;
    return ax0 < bx1 && bx0 < ax1 && ay0 < by1 && by0 < ay1;
}

float Runner::window (Kind k, float v) noexcept
{
    const auto s = shape (k);
    if (! s.jump)
        return 0.0f;
    const float need = s.y + s.h - 1.0f - kHitY0;   // выше этой высоты ноги проходят над препятствием
    if (need >= kJumpHeight)
        return 0.0f;
    const float above = kAirTime * std::sqrt (1.0f - need / kJumpHeight);   // сколько прыжок держит над ним
    const float overlap = (s.w - 2.0f + (kHitX1 - kHitX0)) / v;             // сколько оно идёт под Джанго
    return above - overlap;
}

bool Runner::passable (Kind k, float v) noexcept
{
    const auto s = shape (k);
    if (s.y >= kHitY1) return true;                          // высоко: бежишь под ним
    if (s.duck && s.y >= kDuckY1) return true;               // пригнулся — прошёл
    return s.jump && window (k, v) >= kMinWindow;            // перепрыгнул с запасом
}

float Runner::random01()
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return (float) (rng & 0xffffff) / (float) 0x1000000;
}

void Runner::reset (uint32_t seed, float viewWidth)
{
    rng = seed != 0 ? seed : 0x9e3779b9u;
    setView (viewWidth);
    state = State::ready;
    time = distance = 0.0f;
    speed = kSpeedMin;
    y = vy = 0.0f;
    onGround = true;
    ducking = duckHeld = false;
    pickups = 0;
    things.clear();
    notes.clear();
    nextIn = view * 0.7f;
    acc = buffered = 0.0f;
    last = beforeLast = Kind::count;
    lastMilestone = 0;
}

void Runner::press()
{
    if (state == State::ready)
        state = State::running;   // первое нажатие — побежали
    if (state != State::running)
        return;
    if (onGround)
    {
        ducking = false;
        vy = kJumpSpeed;
        onGround = false;
        ++jumps;
    }
    else
        buffered = 0.12f;   // нажал чуть раньше приземления — прыгнет, как коснётся пола
}

void Runner::setDuck (bool down)
{
    duckHeld = down;
    if (state == State::ready && down)
        state = State::running;
    if (state != State::running)
        return;
    if (! onGround && down)
        vy = std::min (vy, -kJumpSpeed * 0.8f);   // в воздухе — вниз быстрее
    ducking = down && onGround;
}

void Runner::update (float dt)
{
    acc += std::clamp (dt, 0.0f, 0.1f);
    while (acc >= kStep)
    {
        acc -= kStep;
        tick();
    }
}

void Runner::spawn()
{
    // что можно поставить на этой скорости: открыто, проходится с запасом, не третье одинаковое подряд
    constexpr int weights[] = { 3, 3, 3, 2, 2, 2, 2, 2, 2 };
    Kind pool[(int) Kind::count];
    int poolWeights[(int) Kind::count];
    int n = 0, total = 0;
    for (int i = 0; i < (int) Kind::count; ++i)
    {
        const auto k = (Kind) i;
        if (speed < shape (k).unlock || ! passable (k, speed))
            continue;
        if (k == last && k == beforeLast)
            continue;
        pool[n] = k;
        poolWeights[n] = weights[i];
        total += weights[i];
        ++n;
    }
    Kind k = Kind::amp;
    if (n > 0)
    {
        int r = (int) (random01() * (float) total);
        for (int i = 0; i < n; ++i)
        {
            if (r < poolWeights[i]) { k = pool[i]; break; }
            r -= poolWeights[i];
        }
    }
    beforeLast = last;
    last = k;

    const auto s = shape (k);
    things.push_back ({ k, view + 2.0f });
    const float gap = minGap (speed) * (1.0f + random01() * 1.0f);
    nextIn = s.w + gap;

    // нота в просвете — за ней можно прыгнуть, но не обязательно
    if (random01() < 0.35f)
        notes.push_back ({ view + 2.0f + s.w + gap * 0.5f, 4.0f + random01() * 16.0f, false });
}

void Runner::tick()
{
    if (state != State::running)
        return;
    const float dt = kStep;
    time += dt;
    speed = std::min (kSpeedMax, kSpeedMin + kAccel * time);
    const float dx = speed * dt;
    distance += dx;

    // Джанго: прыжок по параболе
    if (! onGround)
    {
        vy -= kGravity * dt;
        y += vy * dt;
        if (y <= 0.0f)
        {
            y = 0.0f;
            vy = 0.0f;
            onGround = true;
            ducking = duckHeld;
            if (buffered > 0.0f)
            {
                buffered = 0.0f;
                ducking = false;
                vy = kJumpSpeed;
                onGround = false;
                ++jumps;
            }
        }
    }
    buffered = std::max (0.0f, buffered - dt);

    // мир едет влево
    for (auto& t : things) t.x -= dx;
    for (auto& nt : notes) nt.x -= dx;
    things.erase (std::remove_if (things.begin(), things.end(), [] (const Thing& t) { return t.x + shape (t.kind).w < -8.0f; }),
                  things.end());
    notes.erase (std::remove_if (notes.begin(), notes.end(), [] (const Note& nt) { return nt.x < -16.0f; }), notes.end());

    nextIn -= dx;
    if (nextIn <= 0.0f)
        spawn();

    // ноты: +25
    const float top = y + (ducking ? kDuckY1 : kHitY1);
    for (auto& nt : notes)
    {
        if (nt.taken) continue;
        const bool overlapX = nt.x < kPlayerX + kHitX1 + 1.0f && nt.x + 8.0f > kPlayerX + kHitX0 - 1.0f;
        const bool overlapY = nt.y < top + 1.0f && nt.y + 8.0f > y + kHitY0;
        if (overlapX && overlapY)
        {
            nt.taken = true;
            ++pickups;
            ++notesTaken;
        }
    }

    for (const auto& t : things)
        if (hits (t, y, ducking))
        {
            state = State::over;
            ++crashes;
            return;
        }

    const int m = (int) (distance / 10.0f) / 100;
    if (m > lastMilestone)
    {
        lastMilestone = m;
        ++milestones;
    }
}
} // namespace tl::game
