#pragma once

#include <functional>
#include <vector>

#include "audio/Chip.h"
#include "game/Runner.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"

namespace tl
{
/**
    «Бегом на джем» — мини-игра на стопе: ткнул в Джанго на сцене, он побежал.
    Пробел, ↑ или клик — прыжок, ↓ — вниз быстрее, Esc или «Выйти» — обратно на сцену.
    Логика и проверка проходимости — в game/Runner; здесь только картинка, звук и ввод.
*/
class GameView final : public juce::Component, private juce::Timer
{
public:
    GameView (Theme& theme, int best);

    void press();   // пробел, ↑, клик
    void drop();    // ↓

    std::function<void()> onClose;
    std::function<void (Cue)> onSound;
    std::function<void (int best)> onBest;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    struct Puff { float worldX, y; double born; };

    void timerCallback() override;
    void restart();
    int scale() const;

    Theme& theme;
    game::Runner run;
    PixelButton btnExit, btnAgain;
    int best = 0;
    bool newBest = false;
    double last = 0.0, overAt = -1.0, milestoneAt = -9.0, clock = 0.0;
    uint32_t seenJumps = 0, seenNotes = 0, seenMilestones = 0, seenCrashes = 0;
    float lastPuffAt = 0.0f;
    std::vector<Puff> puffs;
    struct Pop { float worldX, y; double born; };
    std::vector<Pop> pops;
};
} // namespace tl
