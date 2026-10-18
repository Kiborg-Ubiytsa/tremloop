#pragma once

#include <cstdint>
#include <memory>

namespace tl::fx
{
/** Обработка слоя. Описание — в design/BRANDBOOK.md, раздел «Слои». */
enum class Kind : int
{
    none = 0,   // как сыграно
    bass = 1,   // на одну-две октавы вниз
    pompe = 2   // «чоп» на 2 и 4 и срез низа
};

struct Params
{
    Kind kind = Kind::none;
    int octave = -2;          // бас: −1 или −2
    bool triangle = true;     // бас: true — треугольник приставки по высоте тона, false — честный сдвиг домры
    bool chop24 = true;       // помпа: рубить на 2 и 4 (false — на каждую долю)
    float chopLength = 0.4f;  // помпа: сколько доли звучит аккорд
    float highpassHz = 160.0f;
};

struct Grid
{
    double sampleRate = 48000.0;
    int64_t samplesPerBeat = 16000;
    int beatsPerBar = 4;
};

/**
    Потоковая обработка слоя: вход читается по мере записи, выход отстаёт на несколько десятков миллисекунд.
    Поэтому к моменту, когда слой замкнулся, он уже обработан и сразу звучит обработанным.

    k — номер сэмпла от начала записи. Вход: src[(start + k) % n]. Пока петля пишется, читать можно только k < available;
    после замыкания available — сколько угодно: поток идёт по петле на второй круг.
    Выход по порядку:
      k < n            → main[(start + k) % n] — первый круг, с холодного старта (до него слой молчал);
      n ≤ k < n + seam → seam[k − n] — начало петли ещё раз, с «прогретым» концом: так петля звучит со второго круга.

    Только фоновый поток: reset выделяет память.
*/
class Stream
{
public:
    Stream();
    ~Stream();

    void reset (const Params& p, const Grid& g, int64_t n, int64_t start, int64_t seamLen);

    /** Обрабатывает, сколько позволяет вход, но не больше budget сэмплов выхода. Возвращает produced(). */
    int64_t pump (const float* src, int64_t available, float* main, float* seam, int64_t budget);

    int64_t produced() const noexcept;
    bool finished() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

/** Конец стыка плавно переходит в первый круг: последние fadeLen сэмплов seam — смесь с main. */
void blendSeam (float* seam, const float* main, int64_t n, int64_t start, int64_t seamLen, int64_t fadeLen);

/** Замкнутая петля целиком: конец переходит в начало без щелчка. Для проверок и разовых задач. */
void process (const Params& p, const Grid& g, const float* in, float* out, int64_t n);

/** Средняя частота основного тона (Гц) или 0 — для проверок. */
double medianPitch (const float* x, int64_t n, double sampleRate);
} // namespace tl::fx
