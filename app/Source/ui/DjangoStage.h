#pragma once

#include <vector>

#include "audio/Engine.h"
#include "ui/Theme.h"

namespace tl
{
/**
    Сцена-платформер: пиксельный Джанго бежит по тактам квадрата вместо бегунка.
    Прыгает на «раз», красит такты при записи, дымит, отвечает на события ядра.
    Поведение описано в design/BRANDBOOK.md, раздел «Персонаж».
*/
class DjangoStage
{
public:
    /** Раз в кадр: сравнивает снимок ядра с прошлым и запускает реакции. */
    void update (const Engine::View& v, double nowSeconds);
    void paint (juce::Graphics& g, juce::Rectangle<int> area, const tokens::Palette& p, int scale = 4);
    void setReducedMotion (bool r) noexcept { reduce = r; }
    /** Нельзя: «ушибся» — поза, дрожь и две звёздочки над головой. */
    void error() { fire (React::error, 2.0); }
    /** Пока Джанго летит в интро на своё место, сцена его не рисует. */
    void setHidden (bool h) noexcept { hidden = h; }

    /** Левый верхний угол спрайта в покое — точка, куда приземляется Джанго из интро. */
    static juce::Point<int> homeTopLeft (juce::Rectangle<int> area, int scale = 4);

private:
    enum class React { none, rec, closed, brk, undo, fin, error };
    struct Note { int dx; double born; int colour; };   // 0 неон, 1 бархат, 2 латунь
    struct Puff { int x, y; double born; int dir; };

    void fire (React r, double len);
    void burst (int colour, int n);

    Engine::View view, prev;
    bool hasPrev = false, reduce = false, hidden = false;
    uint32_t lastExec = 0;
    double absBeats = 0.0, lastNow = 0.0;
    React react = React::none;
    double reactAt = 0.0, reactLen = 0.0;
    double jumpAt = -99.0, jumpLen = 1.0;
    int jumpH = 6;
    int lastBar = -1;
    double undoFlash = -99.0, lastPuff = -99.0;
    std::vector<Note> notes;
    std::vector<Puff> puffs;
};
} // namespace tl
