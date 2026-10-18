#pragma once

#include <functional>

#include "ui/Theme.h"

namespace tl
{
/**
    Интро при запуске: вордмарк проявляется дизерингом, Джанго выходит под луч и играет под джингл,
    потом прыжком перелетает на своё место на сцене, а экран интро растворяется. Любая клавиша — пропустить.
*/
class IntroView final : public juce::Component, private juce::Timer
{
public:
    IntroView (Theme& theme, std::function<juce::Point<int>()> homeTopLeft);

    /** Звук готов — можно начинать (джингл и картинка идут вместе). */
    void begin (double nowSeconds);
    bool begun() const noexcept { return started; }
    /** Перейти сразу к прыжку на место. */
    void skip();

    std::function<void()> onFinished;

    void paint (juce::Graphics& g) override;
    void mouseUp (const juce::MouseEvent&) override { skip(); }

    static constexpr double kJumpAt = 5.75, kLandAt = 6.55, kEnd = 6.9;

private:
    void timerCallback() override;
    double time() const;

    Theme& theme;
    std::function<juce::Point<int>()> home;
    bool started = false, finished = false;
    double t0 = 0.0, skipShift = 0.0;
    juce::Image mask;
};

/** Экран «Сет пройден»: Джанго кланяется, фанфара. Пробел или клик — снова с первой песни. */
class SetEndView final : public juce::Component, private juce::Timer
{
public:
    explicit SetEndView (Theme& theme);
    void paint (juce::Graphics& g) override;
    void mouseUp (const juce::MouseEvent&) override { if (onClick) onClick(); }
    std::function<void()> onClick;

private:
    void timerCallback() override { repaint(); }
    Theme& theme;
    double t0;
};
} // namespace tl
