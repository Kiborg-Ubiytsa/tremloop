#pragma once

#include <array>
#include <cstdint>

namespace tl
{
/** Звуки интерфейса. Названия — как в брендбуке (раздел «Звук»). */
enum class Cue : int
{
    none = 0,
    count,        // отсчёт, обычная доля
    countOne,     // отсчёт, «раз» на октаву выше
    metro,        // метроном
    metroOne,
    armed,        // нажатие принято, ждём долю
    rec,          // запись пошла
    closed,       // квадрат замкнулся
    undo,         // слой снят
    brk,          // брейк
    fin,          // финал песни: арпеджио Am6
    error,        // нельзя
    jingle,       // джингл интро
    fanfare,      // конец сета
    talk,         // голос Джанго в обучении: слог
    talk2,        // слог тоном выше
    jump,         // игра: прыжок
    coin,         // игра: поймал ноту
    point,        // игра: ещё сотня очков
    crash,        // игра: врезался
    kCount
};

/** Нота партитуры: время и длительность в секундах, канал 0–1 пульс, 2 треугольник, 3 шум. */
struct ChipNote
{
    float start, dur;
    int channel;
    int midi;
    float vol;
    float duty;
};

/**
    Маленький синтезатор в духе приставки: два пульса, четырёхбитный треугольник и шум.
    Три независимых плеера: щелчки (отсчёт, метроном), сигналы и музыка (джингл, фанфара).
    Только звуковой поток, без выделения памяти.
*/
class Chip
{
public:
    void prepare (double sampleRate) noexcept;
    void trigger (Cue c) noexcept;
    float next() noexcept;
    bool musicPlaying() const noexcept { return players[2].active; }

    struct Score
    {
        const ChipNote* notes = nullptr;
        int count = 0;
        float length = 0.0f;
    };
    static Score score (Cue c) noexcept;

private:
    static constexpr int kMaxNotes = 96;
    struct Player
    {
        Score s;
        double t = 0.0;
        int first = 0;
        bool active = false;
        std::array<double, kMaxNotes> phase {};
        std::array<uint16_t, kMaxNotes> lfsr {};
    };
    std::array<Player, 3> players;
    double sr = 48000.0, dt = 1.0 / 48000.0;
};
} // namespace tl
