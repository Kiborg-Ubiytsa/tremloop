#pragma once

#include <functional>
#include <vector>

#include "audio/Chip.h"
#include "game/Runner.h"
#include "ui/Theme.h"

namespace tl
{
/**
    «Бегом на джем» прямо в полосе «сейчас», где Джанго бегает во время песни. Не компонент, а рисовальщик,
    как DjangoStage: сцена отдаёт ему область, время и нажатия. Логика и проверка проходимости — в game/Runner.
*/
class GameStrip
{
public:
    void start (int best, juce::Rectangle<int> area, double now);
    void stop() { on = false; }
    bool active() const noexcept { return on; }

    void press (double now);       // пробел, ↑, клик: прыжок; после удара — заново
    void setDuck (bool down);      // ↓ держат
    void update (double now, juce::Rectangle<int> area);
    void paint (juce::Graphics& g, juce::Rectangle<int> area, const tokens::Palette& p);

    static int scaleFor (juce::Rectangle<int> area) { return juce::jlimit (2, 4, area.getHeight() / 52); }

    std::function<void (Cue)> onSound;
    std::function<void (int best)> onBest;

private:
    struct Puff { float worldX, y; double born; };
    struct Pop { float worldX, y; double born; };

    void restart (double now, juce::Rectangle<int> area);

    game::Runner run;
    bool on = false;
    int best = 0;
    double last = 0.0, overAt = -1.0, milestoneAt = -9.0, clock = 0.0;
    uint32_t seenJumps = 0, seenNotes = 0, seenMilestones = 0, seenCrashes = 0;
    float lastPuffAt = 0.0f;
    juce::Rectangle<int> lastArea;
    std::vector<Puff> puffs;
    std::vector<Pop> pops;
};
} // namespace tl
