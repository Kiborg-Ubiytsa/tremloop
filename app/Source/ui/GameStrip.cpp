#include "GameStrip.h"

#include <algorithm>
#include <cmath>

namespace tl
{
namespace
{
    juce::Point<int> ember (const sprites::Bitmap& b)
    {
        for (int y = 0; y < b.h; ++y)
            for (int x = 0; x < b.w; ++x)
                if (b.rows[y][x] == 'E') return { x, y };
        return { -1, -1 };
    }

    juce::String digits (int v) { return juce::String (juce::jlimit (0, 99999, v)).paddedLeft ('0', 5); }
    constexpr int kTileH = 6;   // кирпичи под ногами — как в полосе во время песни
}

void GameStrip::start (int bestScore, juce::Rectangle<int> area, double now)
{
    best = bestScore;
    on = true;
    restart (now, area);
}

void GameStrip::restart (double now, juce::Rectangle<int> area)
{
    const int s = scaleFor (area);
    run.reset ((uint32_t) juce::Time::currentTimeMillis(), (float) area.getWidth() / (float) s);
    run.start();
    seenJumps = run.jumps;
    seenNotes = run.notesTaken;
    seenMilestones = run.milestones;
    seenCrashes = run.crashes;
    overAt = -1.0;
    puffs.clear();
    pops.clear();
    lastPuffAt = 0.0f;
    last = now;
    lastArea = area;
}

void GameStrip::press (double now)
{
    if (! on) return;
    if (run.state == game::Runner::State::over)
    {
        if (now - overAt > 0.45)   // после удара пару мгновений не перезапускаем: жмут по инерции
            restart (now, lastArea);
        return;
    }
    run.press();
}

void GameStrip::setDuck (bool down)
{
    if (on) run.setDuck (down);
}

void GameStrip::update (double now, juce::Rectangle<int> area)
{
    if (! on) return;
    const double dt = juce::jlimit (0.0, 0.1, now - last);
    last = now;
    clock += dt;
    if (area != lastArea)
    {
        run.setView ((float) area.getWidth() / (float) scaleFor (area));
        lastArea = area;
    }
    run.update ((float) dt);

    auto sound = [this] (Cue c) { if (onSound) onSound (c); };
    if (run.jumps != seenJumps) { seenJumps = run.jumps; sound (Cue::jump); }
    if (run.notesTaken != seenNotes)
    {
        seenNotes = run.notesTaken;
        sound (Cue::coin);
        pops.push_back ({ run.distance + game::Runner::kPlayerX + 8.0f, run.y + 24.0f, now });
    }
    if (run.milestones != seenMilestones) { seenMilestones = run.milestones; milestoneAt = now; sound (Cue::point); }
    if (run.crashes != seenCrashes)
    {
        seenCrashes = run.crashes;
        overAt = now;
        sound (Cue::crash);
        if (run.score() > best)
        {
            best = run.score();
            if (onBest) onBest (best);
        }
    }

    // дым от сигареты остаётся на месте — за Джанго тянется шлейф
    if (run.state == game::Runner::State::running && run.distance - lastPuffAt > 10.0f)
    {
        lastPuffAt = run.distance;
        const auto& pose = ! run.onGround ? sprites::djangoJump : run.ducking ? sprites::djangoDuck : sprites::djangoRun0;
        const auto e = ember (pose);
        if (e.x >= 0)
            puffs.push_back ({ run.distance + game::Runner::kPlayerX + (float) e.x, std::round (run.y) + (float) (23 - e.y), now });
    }
    puffs.erase (std::remove_if (puffs.begin(), puffs.end(), [now] (const Puff& p) { return now - p.born > 1.5; }), puffs.end());
    pops.erase (std::remove_if (pops.begin(), pops.end(), [now] (const Pop& p) { return now - p.born > 0.8; }), pops.end());
}

void GameStrip::paint (juce::Graphics& g, juce::Rectangle<int> area, const tokens::Palette& p)
{
    using game::Kind;
    using game::Runner;
    const int S = scaleFor (area);
    const int ox = area.getX();
    const int ground = area.getBottom() - kTileH * S;   // верх кирпичей
    const float dist = run.distance;
    const double now = last;
    juce::Graphics::ScopedSaveState clip (g);
    g.reduceClipRegion (area);

    // кирпичи едут вместе с миром
    {
        const int brick = 12, off = (int) dist % brick;
        g.setColour (p.brick);
        g.fillRect (area.getX(), ground, area.getWidth(), kTileH * S);
        g.setColour (p.frame);
        g.fillRect (area.getX(), ground, area.getWidth(), S);
        g.setColour (p.panel);
        const int mid = ground + (kTileH / 2) * S;
        g.fillRect (area.getX(), mid, area.getWidth(), S);
        for (int x = -off; x < area.getWidth() / S + brick; x += brick)
        {
            g.fillRect (ox + (x + 3) * S, ground + S, S, mid - ground - S);
            g.fillRect (ox + (x + 9) * S, mid + S, S, area.getBottom() - mid - S);
        }
    }

    auto worldY = [&] (float y, int h) { return ground - (int) (std::round (y) + (float) h) * S; };
    auto worldX = [&] (float x) { return ox + (int) std::floor (x) * S; };

    for (const auto& n : run.notes)
        if (! n.taken)
            px::bitmap (g, sprites::gameNote, worldX (n.x), worldY (n.y, 8), S, ((int) (n.x / 40.0f)) % 2 ? p.neon : p.brass);

    for (const auto& t : run.things)
    {
        const int x = worldX (t.x);
        switch (t.kind)
        {
            case Kind::stand:     px::sprite (g, sprites::gameStand, x, worldY (0, 15), S, p); break;
            case Kind::amp:       px::sprite (g, sprites::gameAmp, x, worldY (0, 10), S, p); break;
            case Kind::domraCase: px::sprite (g, sprites::gameDomraCase, x, worldY (0, 7), S, p); break;
            case Kind::mic:       px::sprite (g, sprites::gameMic, x, worldY (0, 19), S, p); break;
            case Kind::ampPair:
                px::sprite (g, sprites::gameAmp, x, worldY (0, 10), S, p);
                px::sprite (g, sprites::gameAmp, x + 12 * S, worldY (0, 10), S, p);
                break;
            case Kind::ampStack:
                px::sprite (g, sprites::gameAmp, x, worldY (0, 10), S, p);
                px::sprite (g, sprites::gameAmp, x, worldY (10, 10), S, p);
                break;
            case Kind::discLow:
            case Kind::discMid:
            case Kind::discHigh:
            {
                const auto& d = ((int) (clock * 8.0) % 2) ? sprites::gameDisc1 : sprites::gameDisc0;
                px::sprite (g, d, x, worldY (game::shape (t.kind).y, 9), S, p);
                break;
            }
            case Kind::count: break;
        }
    }

    g.setColour (p.djSmoke);
    for (const auto& pf : puffs)
    {
        const double age = now - pf.born;
        const int x = worldX (pf.worldX - dist);
        const int y = worldY (pf.y + (float) (age * 6.0), 1);
        if (age < 0.5) g.fillRect (x, y, S, S);
        else if (age < 1.0) { g.fillRect (x, y, S, S); g.fillRect (x + S, y - S, S, S); }
        else { g.fillRect (x - S, y, S, S); g.fillRect (x + S, y, S, S); g.fillRect (x, y - 2 * S, S, S); }
    }

    // Джанго; удар — поза «ушибся», дрожь и звёздочки, как при ошибке на сцене
    {
        const bool over = run.state == Runner::State::over;
        const sprites::Bitmap* pose = &sprites::djangoIdle0;
        int shake = 0;
        if (over)
        {
            pose = &sprites::djangoBonk;
            if (now - overAt < 0.6) shake = ((int) ((now - overAt) * 24.0) % 2) ? S : -S;
        }
        else if (! run.onGround) pose = &sprites::djangoJump;
        else if (run.ducking) pose = &sprites::djangoDuck;
        else
        {
            const sprites::Bitmap* frames[] = { &sprites::djangoRun0, &sprites::djangoRun1, &sprites::djangoRun2 };
            pose = frames[(int) (dist / 6.0f) % 3];
        }
        const int x = ox + (int) Runner::kPlayerX * S + shake, y = worldY (run.y, 23);
        px::sprite (g, *pose, x, y, S, p);
        if (over)
            px::stars (g, x + 8 * S, y + 2 * S, S, now - overAt, p.brass);
    }

    for (const auto& pp : pops)
    {
        const double age = now - pp.born;
        const int x = worldX (pp.worldX - dist);
        px::label (g, "+25", { x - 40, worldY (pp.y + (float) (age * 20.0), 4), 80, 16 }, 16.0f, p.brass, juce::Justification::centred);
    }

    // счёт — в правом верхнем углу, рядом с кнопкой выхода
    {
        auto hud = area.withHeight (20).withTrimmedRight (56);
        const bool flash = now - milestoneAt < 0.9 && ((int) ((now - milestoneAt) * 6.0) % 2) == 1;
        if (! flash)
            px::label (g, digits (run.score()), hud.removeFromRight (96), 16.0f, p.ink, juce::Justification::centredRight);
        else
            hud.removeFromRight (96);
        hud.removeFromRight (24);
        px::label (g, txt ("Рекорд ") + digits (best), hud, 16.0f, p.inkDim, juce::Justification::centredRight);
    }
}
} // namespace tl
