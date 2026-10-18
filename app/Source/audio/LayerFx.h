#pragma once

#include <cstdint>

namespace tl::fx
{
/** Обработка слоя после записи. Описание — в design/BRANDBOOK.md, раздел «Слои». */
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
    Обрабатывает замкнутую петлю длиной n: конец переходит в начало без щелчка.
    Индекс в буфере совпадает с позицией в квадрате, поэтому сетка долей — i % samplesPerBeat.
    Работает в фоновом потоке: может выделять память и думать долго (десятые доли секунды).
*/
void process (const Params& p, const Grid& g, const float* in, float* out, int64_t n);

/** Средняя частота основного тона петли (Гц) или 0 — для проверок. */
double medianPitch (const float* x, int64_t n, double sampleRate);
} // namespace tl::fx
