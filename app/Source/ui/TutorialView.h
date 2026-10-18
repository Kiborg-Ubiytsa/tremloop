#pragma once

#include <functional>

#include "ui/Theme.h"
#include "ui/Widgets.h"

namespace tl
{
/**
    Обучение при первом запуске: Джанго рассказывает, как играть, в окне диалога в духе приставки.
    Окно поверх сцены: всё вокруг притушено шахматкой, нужная часть экрана подсвечена латунной рамкой.
    Управление то же, что на сцене: тап — дальше, держать — назад; мышью — клик и долгое нажатие.
    Два шага ждут настоящего тапа и удержания. Кнопка «Пропустить» — то же, что Esc.
    Esc — пропустить. Снова открыть — кнопка «?» или клавиша H. Клик мышью — то же, что тап.
*/
class TutorialView final : public juce::Component, private juce::Timer
{
public:
    /** Что подсвечивать на сцене. */
    enum class Target { none, header, now, layers, setlist, song, key };

    TutorialView (Theme& theme, std::function<juce::Rectangle<int> (Target)> targetRect);

    void tap();     // пробел коротко или клик
    void hold();    // пробел держали 0,8 с

    /** Звук на событие: голос по слогам, учебный тап или удержание удались, не то нажатие. */
    enum class Sound { blipLow, blipHigh, tapOk, holdOk, wrong };

    std::function<void()> onFinished;           // дошли до конца
    std::function<void (Sound)> onSound;

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    enum class Wait { next, tap, hold };
    struct Step
    {
        const char* text;
        Target target;
        Wait wait;
        const sprites::Bitmap* a;   // поза, пока говорит, — чередуется с b
        const sprites::Bitmap* b;
        bool flip;
    };
    static const Step steps[];
    static const int numSteps;

    void timerCallback() override;
    void go (int index);
    void layout();
    int revealed() const;
    bool typing() const { return revealed() < glyphs.getNumGlyphs(); }

    Theme& theme;
    std::function<juce::Rectangle<int> (Target)> rect;
    int index = 0, lastBlip = 0, syllable = 0;
    double stepAt = 0.0, shakeAt = -9.0, cheerAt = -9.0, openedAt = 0.0;
    bool typedOut = false;
    double mouseDownAt = -1.0;   // долгое нажатие мышью — то же, что держать пробел
    bool mouseHoldFired = false;
    PixelButton btnSkip;

    // раскладка текущего шага: пересчитывается при смене шага или размера окна
    int laidIndex = -1, laidW = 0, laidH = 0;
    juce::GlyphArrangement glyphs;
    juce::Rectangle<int> spot, dialog;
    int textHeight = 0;
};
} // namespace tl
