#include "GameView.h"

#include <algorithm>
#include <cmath>

namespace tl
{
namespace
{
    double nowSec() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }

    juce::Point<int> ember (const sprites::Bitmap& b)
    {
        for (int y = 0; y < b.h; ++y)
            for (int x = 0; x < b.w; ++x)
                if (b.rows[y][x] == 'E') return { x, y };
        return { -1, -1 };
    }

    juce::String digits (int v) { return juce::String (juce::jlimit (0, 99999, v)).paddedLeft ('0', 5); }
}

GameView::GameView (Theme& t, int b)
    : theme (t),
      btnExit (t, txt ("Выйти"), txt ("Обратно на сцену — Esc")),
      btnAgain (t, txt ("Ещё раз"), txt ("Заново — пробел или клик"), PixelButton::Style::primary),
      best (b)
{
    setOpaque (true);
    setWantsKeyboardFocus (false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    addAndMakeVisible (btnExit);
    addChildComponent (btnAgain);
    btnExit.onClick = [this] { if (onClose) onClose(); };
    btnAgain.onClick = [this] { restart(); run.press(); };
    run.reset ((uint32_t) juce::Time::currentTimeMillis(), 300.0f);
    last = nowSec();
    startTimerHz (60);
}

int GameView::scale() const
{
    return juce::jlimit (4, 8, juce::jmin (getWidth() / 320, getHeight() / 160));
}

void GameView::resized()
{
    btnExit.setBounds (getWidth() - 32 - 128, 32, 128, 44);
    btnAgain.setBounds (getWidth() / 2 - 96, (int) (getHeight() * 0.36) + 96, 192, 44);
    if (run.state == game::Runner::State::ready)
        run.reset ((uint32_t) juce::Time::currentTimeMillis(), (float) getWidth() / (float) scale());
    else
        run.setView ((float) getWidth() / (float) scale());
}

void GameView::restart()
{
    run.reset ((uint32_t) juce::Time::currentTimeMillis(), (float) getWidth() / (float) scale());
    seenJumps = run.jumps;
    seenNotes = run.notesTaken;
    seenMilestones = run.milestones;
    seenCrashes = run.crashes;
    overAt = -1.0;
    newBest = false;
    puffs.clear();
    pops.clear();
    lastPuffAt = 0.0f;
    btnAgain.setVisible (false);
}

void GameView::press()
{
    if (run.state == game::Runner::State::over)
    {
        if (nowSec() - overAt > 0.45)   // не перезапускать, пока жмут по инерции после удара
        {
            restart();
            run.press();
        }
        return;
    }
    run.press();
}

void GameView::drop() { run.drop(); }

void GameView::mouseDown (const juce::MouseEvent&) { press(); }

void GameView::timerCallback()
{
    const double now = nowSec();
    const double dt = juce::jlimit (0.0, 0.1, now - last);
    last = now;
    clock += dt;
    run.update ((float) dt);

    auto sound = [this] (Cue c) { if (onSound) onSound (c); };
    if (run.jumps != seenJumps) { seenJumps = run.jumps; sound (Cue::jump); }
    if (run.notesTaken != seenNotes)
    {
        seenNotes = run.notesTaken;
        sound (Cue::coin);
        pops.push_back ({ run.distance + game::Runner::kPlayerX + 8.0f, run.y + 26.0f, now });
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
            newBest = true;
            if (onBest) onBest (best);
        }
        btnAgain.setVisible (true);
    }

    // дым от сигареты остаётся на месте — за Джанго тянется шлейф
    if (run.state == game::Runner::State::running && run.distance - lastPuffAt > 10.0f)
    {
        lastPuffAt = run.distance;
        const auto e = ember (run.onGround ? sprites::djangoRun0 : sprites::djangoJump);
        if (e.x >= 0)
            puffs.push_back ({ run.distance + game::Runner::kPlayerX + (float) e.x, std::round (run.y) + (float) (23 - e.y), now });
    }
    puffs.erase (std::remove_if (puffs.begin(), puffs.end(), [now] (const Puff& p) { return now - p.born > 1.5; }), puffs.end());
    pops.erase (std::remove_if (pops.begin(), pops.end(), [now] (const Pop& p) { return now - p.born > 0.8; }), pops.end());
    repaint();
}

void GameView::paint (juce::Graphics& g)
{
    using game::Kind;
    using game::Runner;
    const auto& p = theme.palette();
    const int W = getWidth(), H = getHeight(), S = scale();
    const int ground = ((int) (H * 0.72) / S) * S;
    const double now = nowSec();
    const float dist = run.distance;
    g.fillAll (p.bg);

    // задник клуба: стена шахматкой, пилястры и гирлянда едут медленнее пола — глубина
    {
        const int wallTop = ((int) (H * 0.30) / S) * S;
        px::dither (g, { 0, wallTop, W, ground - wallTop }, p.panel);
        const int span = 64, off = (int) (dist * 0.5f) % span;
        g.setColour (p.panel);
        for (int x = -off; x < W / S + span; x += span)
            g.fillRect (x * S, wallTop, 6 * S, ground - wallTop);
        // гирлянда: провод и лампочки, каждая третья горит латунью
        const int wire = wallTop - 10 * S, bulbSpan = 24, boff = (int) (dist * 0.25f) % bulbSpan;
        g.setColour (p.frame);
        g.fillRect (0, wire, W, S);
        for (int x = -boff, k = (int) (dist * 0.25f) / bulbSpan; x < W / S + bulbSpan; x += bulbSpan, ++k)
        {
            g.setColour (p.frame);
            g.fillRect ((x + 1) * S, wire + S, S, S);
            const bool lit = ((k % 3) + 3) % 3 == 0 && ((int) (clock * 2.0) + k) % 2 == 0;
            g.setColour (lit ? p.brass : p.frame);
            g.fillRect (x * S, wire + 2 * S, 3 * S, 3 * S);
        }
    }

    // пол: кирпичи едут вместе с миром
    {
        g.setColour (p.frame);
        g.fillRect (0, ground, W, S);
        const int brick = 12, off = (int) dist % brick;
        for (int row = 0; row < 3; ++row)
        {
            const int y = ground + S + row * 4 * S;
            g.setColour (p.brick);
            g.fillRect (0, y, W, 3 * S);
            g.setColour (p.bg);
            const int shift = (row % 2) * (brick / 2);
            for (int x = -off - brick + shift; x < W / S + brick; x += brick)
                g.fillRect ((x) * S, y, S, 3 * S);
        }
    }

    auto worldY = [&] (float y, int h) { return ground - (int) (std::round (y) + (float) h) * S; };

    // ноты: за ними можно прыгнуть
    for (const auto& n : run.notes)
        if (! n.taken)
            px::bitmap (g, sprites::gameNote, (int) std::floor (n.x) * S, worldY (n.y, 8), S, ((int) (n.x / 40.0f)) % 2 ? p.neon : p.brass);

    // препятствия
    for (const auto& t : run.things)
    {
        const int x = (int) std::floor (t.x) * S;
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

    // дым
    g.setColour (p.djSmoke);
    for (const auto& pf : puffs)
    {
        const double age = now - pf.born;
        const int x = (int) std::floor (pf.worldX - dist) * S;
        const int y = worldY (pf.y + (float) (age * 6.0), 1);
        if (age < 0.5) g.fillRect (x, y, S, S);
        else if (age < 1.0) { g.fillRect (x, y, S, S); g.fillRect (x + S, y - S, S, S); }
        else { g.fillRect (x - S, y, S, S); g.fillRect (x + S, y, S, S); g.fillRect (x, y - 2 * S, S, S); }
    }

    // Джанго
    {
        const sprites::Bitmap* pose = &sprites::djangoIdle0;
        if (run.state == Runner::State::over) pose = &sprites::djangoBonk;
        else if (run.state == Runner::State::ready) pose = ((int) (clock * 2.0) % 2) ? &sprites::djangoIdle1 : &sprites::djangoIdle0;
        else if (! run.onGround) pose = &sprites::djangoJump;
        else
        {
            const sprites::Bitmap* frames[] = { &sprites::djangoRun0, &sprites::djangoRun1, &sprites::djangoRun2 };
            pose = frames[(int) (dist / 6.0f) % 3];
        }
        px::sprite (g, *pose, (int) Runner::kPlayerX * S, worldY (run.y, 23), S, p);
    }

    // +25 у пойманной ноты
    for (const auto& pp : pops)
    {
        const double age = now - pp.born;
        const int x = (int) std::floor (pp.worldX - dist) * S;
        px::label (g, "+25", { x - 40, worldY (pp.y + (float) (age * 20.0), 4), 80, 16 }, 16.0f, p.brass, juce::Justification::centred);
    }

    // шапка: название, как играть, счёт
    {
        auto top = juce::Rectangle<int> (32, 32, W - 64, 44);
        px::label (g, txt ("Бегом на джем"), top.withHeight (24), 16.0f, p.brass);
        px::text (g, txt ("Пробел, ↑ или клик — прыжок · ↓ — вниз · Esc — на сцену"), top.withTrimmedTop (28).withHeight (20),
                  14.0f, p.inkDim);
        auto scoreBox = juce::Rectangle<int> (W - 32 - 128 - 24 - 260, 28, 260, 40);
        const bool flash = now - milestoneAt < 0.9 && ((int) ((now - milestoneAt) * 6.0) % 2) == 1;
        if (! flash)
            px::label (g, digits (run.score()), scoreBox, 32.0f, p.ink, juce::Justification::centredRight);
        px::label (g, txt ("Рекорд ") + digits (best), scoreBox.translated (0, 40).withHeight (20), 16.0f, p.inkDim,
                   juce::Justification::centredRight);
    }

    const int midY = (int) (H * 0.36);
    if (run.state == Runner::State::ready)
    {
        if (((int) (clock * 2.5) % 2) == 0)
            px::label (g, txt ("Пробел — побежали"), { 0, midY, W, 32 }, 16.0f, p.brass, juce::Justification::centred);
        px::text (g, txt ("Джанго опаздывает на джем. Пюпитры, комбики, кейсы — перепрыгивай.\n"
                          "Пластинку над головой — пропусти. Ноты — в копилку."),
                  { 0, midY + 44, W, 48 }, 16.0f, p.ink, juce::Justification::centredTop, false, 2);
    }
    else if (run.state == Runner::State::over)
    {
        px::label (g, txt ("Ой"), { 0, midY - 8, W, 40 }, 32.0f, p.brass, juce::Justification::centred);
        px::label (g, newBest ? txt ("Новый рекорд ") + digits (best) : txt ("Счёт ") + digits (run.score()),
                   { 0, midY + 44, W, 24 }, 16.0f, p.ink, juce::Justification::centred);
        px::text (g, txt ("ПРОБЕЛ — ЕЩЁ РАЗ · ESC — НА СЦЕНУ"), { 0, midY + 152, W, 20 }, 13.0f, p.inkDim,
                  juce::Justification::centred, true);
    }
}
} // namespace tl
