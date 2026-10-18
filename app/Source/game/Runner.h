#pragma once

#include <cstdint>
#include <vector>

namespace tl::game
{
/**
    «Бегом на джем» — раннер в духе динозаврика прямо в полосе, где Джанго бегает во время песни.
    Пюпитры, комбики и кейсы перепрыгивают, пластинку на уровне головы пропускают пригнувшись,
    высокую — просто пробегают под ней. Чистый C++ без JUCE, чтобы проходимость проверял бот.

    Мир в арт-пикселях: x вправо от левого края полосы, y вверх от пола. Время — секунды.
    Генератор ставит только то, что на текущей скорости проходится с запасом по времени,
    и разносит препятствия так, чтобы между ними всегда помещался целый прыжок и реакция.
*/
enum class Kind : int
{
    stand,      // пюпитр
    amp,        // комбик
    domraCase,  // кейс домры
    mic,        // микрофонная стойка
    ampPair,    // два комбика рядом
    ampStack,   // комбик на комбике
    discLow,    // пластинка низко — перепрыгнуть
    discMid,    // пластинка на уровне головы — пригнуться
    discHigh,   // пластинка высоко — пробежать под ней
    count
};

struct Shape
{
    float w, h, y;     // размер и высота низа над полом
    bool jump, duck;   // проходится прыжком, проходится пригнувшись
    float unlock;      // с какой скорости появляется
};
Shape shape (Kind k) noexcept;

struct Thing { Kind kind; float x; };
struct Note { float x, y; bool taken; };

class Runner
{
public:
    // прыжок: 24 арт-пикселя (выше любого препятствия), в воздухе 0,56 с — помещается в полосу «сейчас»
    static constexpr float kJumpHeight = 24.0f, kAirTime = 0.56f;
    static constexpr float kGravity = 8.0f * kJumpHeight / (kAirTime * kAirTime);
    static constexpr float kJumpSpeed = 4.0f * kJumpHeight / kAirTime;
    // скорость растёт от 90 до 200 арт-пикселей в секунду за сто секунд
    static constexpr float kSpeedMin = 90.0f, kSpeedMax = 200.0f, kAccel = 1.1f;
    // Джанго: левый край спрайта 16×24 и хитбокс внутри него (по x от левого края, по y от пола)
    static constexpr float kPlayerX = 12.0f, kHitX0 = 5.0f, kHitX1 = 12.0f, kHitY0 = 1.0f, kHitY1 = 21.0f, kDuckY1 = 13.0f;
    static constexpr float kMinWindow = 0.15f;      // самое узкое окно, когда прыжок ещё спасает
    static constexpr float kReserve = 0.25f;        // запас на реакцию между препятствиями сверх прыжка
    static constexpr float kStep = 1.0f / 120.0f;

    enum class State { ready, running, over };

    void reset (uint32_t seed, float viewWidth);
    void setView (float viewWidth) noexcept { view = viewWidth > 120.0f ? viewWidth : 120.0f; }
    void start() noexcept { if (state == State::ready) state = State::running; }
    void press();               // пробел, ↑, клик: старт или прыжок
    void setDuck (bool down);   // ↓ держат: на полу — пригнуться, в воздухе — вниз быстрее
    void update (float dt);     // внутри — шаги по 1/120 с

    State state = State::ready;
    float time = 0.0f, distance = 0.0f, speed = kSpeedMin;
    float y = 0.0f, vy = 0.0f;
    bool onGround = true, ducking = false;
    int pickups = 0;
    std::vector<Thing> things;
    std::vector<Note> notes;
    uint32_t jumps = 0, crashes = 0, milestones = 0, notesTaken = 0;   // счётчики событий для звука

    int score() const noexcept { return (int) (distance / 10.0f) + pickups * 25; }

    /** Сколько длится окно, в которое прыжок проходит препятствие на скорости v; для неперепрыгиваемых — 0. */
    static float window (Kind k, float v) noexcept;
    /** Можно ли пройти препятствие на скорости v: прыжком с запасом, пригнувшись или просто под ним. */
    static bool passable (Kind k, float v) noexcept;
    /** Наименьший промежуток между препятствиями на скорости v: целый прыжок и запас на реакцию. */
    static float minGap (float v) noexcept { return v * (kAirTime + kReserve) + 20.0f; }
    /** Пересекаются ли хитбоксы Джанго (ноги на высоте py) и препятствия. */
    static bool hits (const Thing& t, float py, bool duck) noexcept;

    void tick();

private:
    void spawn();
    float random01();

    uint32_t rng = 1;
    float view = 300.0f, nextIn = 0.0f, acc = 0.0f, buffered = 0.0f;
    bool duckHeld = false;
    Kind last = Kind::count, beforeLast = Kind::count;
    int lastMilestone = 0;
};
} // namespace tl::game
