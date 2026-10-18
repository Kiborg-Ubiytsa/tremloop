#pragma once

#include <functional>

#include "ui/Theme.h"

namespace tl
{
/**
    Интро при запуске: вордмарк проявляется дизерингом, Джанго выходит под луч и играет под джингл
    (или под свою музыку интро — тогда играет, сколько она длится), потом прыжком перелетает на своё место
    на сцене, а экран интро растворяется. Любая клавиша — пропустить.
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
    /** Музыка интро длится seconds: Джанго играет до её конца. caption — подпись внизу экрана. */
    void setMusic (double seconds, const juce::String& caption);

    std::function<void()> onFinished, onClick;

    void paint (juce::Graphics& g) override;
    void mouseUp (const juce::MouseEvent&) override { if (onClick) onClick(); else skip(); }

    static constexpr double kJingleJumpAt = 5.75;

private:
    void timerCallback() override;
    double time() const;

    Theme& theme;
    std::function<juce::Point<int>()> home;
    bool started = false, finished = false;
    double t0 = 0.0, skipShift = 0.0;
    double jumpAt = kJingleJumpAt, landAt = kJingleJumpAt + 0.8, endAt = kJingleJumpAt + 1.15;
    juce::String caption;
    juce::Image mask;
};

/** Экран «Сет пройден»: Джанго кланяется, фанфара. Пробел — снова с первой песни. */
class SetEndView final : public juce::Component, private juce::Timer
{
public:
    explicit SetEndView (Theme& theme);
    void paint (juce::Graphics& g) override;

private:
    void timerCallback() override { repaint(); }
    Theme& theme;
    double t0;
};
} // namespace tl
