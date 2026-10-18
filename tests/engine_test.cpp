// Проверки звукового ядра без звуковой карты: python не нужен, JUCE не нужен.
// Сборка: cmake собирает цель tremoloop_engine_tests, запуск — ctest.
#include "../app/Source/audio/Engine.h"

#include <cmath>
#include <cstdio>
#include <vector>

using tl::Engine;
using tl::LayerState;

static int failures = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (! (cond)) { std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++failures; } \
    } while (0)

struct Rig
{
    Engine e;
    std::vector<float> in, l, r;
    Rig() { e.setTempo (180.0); e.setBars (2); e.setMonitor (false); e.setMetronome (false); e.prepare (1000.0); }
    // прогоняет n сэмплов блоками по 64 с постоянным входом x
    void run (long n, float x = 0.0f)
    {
        while (n > 0)
        {
            const int b = (int) std::min<long> (64, n);
            in.assign ((size_t) b, x); l.assign ((size_t) b, 0); r.assign ((size_t) b, 0);
            e.process (in.data(), l.data(), r.data(), b);
            n -= b;
        }
    }
};

int main()
{
    // 1000 Гц, 180 bpm → доля 333 сэмпла, такт 1332, квадрат из 2 тактов = 2664
    const long spb = 333, bar = 4 * spb, loop = 2 * bar;

    {   // старт: такт отсчёта, потом сразу запись первого слоя
        Rig t;
        t.e.tap();
        t.run (1);
        auto v = t.e.view();
        CHECK (v.running && v.countIn);
        t.run (bar);
        v = t.e.view();
        CHECK (! v.countIn);
        CHECK (v.layers[0] == LayerState::rec);
        // пишем квадрат постоянным сигналом 0.5
        t.run (loop - 1, 0.5f);
        v = t.e.view();
        CHECK (v.layers[0] == LayerState::loop);
        // следующий проход: слышим записанное
        t.run (100, 0.0f);
        CHECK (std::abs (t.l.back() - 0.5f) < 1e-6f);
    }

    {   // тап во время записи: следующий слой стартует ровно в момент замыкания
        Rig t;
        t.e.tap();
        t.run (bar + 10);
        CHECK (t.e.view().layers[0] == LayerState::rec);
        t.e.tap();
        t.run (1);
        CHECK (t.e.view().armed);
        t.run (loop);
        auto v = t.e.view();
        CHECK (v.layers[0] == LayerState::loop);
        CHECK (v.layers[1] == LayerState::rec);
        CHECK (! v.armed);
    }

    {   // тап на петле ждёт сильной доли
        Rig t;
        t.e.tap();
        t.run (bar + loop + spb);          // первый слой записан, идём по второй доле
        CHECK (t.e.view().layers[0] == LayerState::loop);
        t.e.tap();
        t.run (spb);
        CHECK (t.e.view().armed);
        CHECK (t.e.view().layers[1] == LayerState::empty);
        t.run (3 * spb);                     // дошли до следующего такта
        CHECK (t.e.view().layers[1] == LayerState::rec);
    }

    {   // назад: отменить запись, снять слой, остановиться
        Rig t;
        t.e.tap();
        t.run (bar + loop + 5);
        t.e.tap();
        t.run (bar);
        CHECK (t.e.view().layers[1] == LayerState::rec);
        t.e.back(); t.run (1);
        CHECK (t.e.view().layers[1] == LayerState::empty);
        t.e.back(); t.run (1);
        CHECK (t.e.view().layers[0] == LayerState::empty);
        CHECK (t.e.view().running);
        t.e.back(); t.run (1);
        CHECK (! t.e.view().running);
    }

    {   // все слои заняты: тап даёт брейк на такт — петля молчит
        Rig t;
        t.e.tap();
        t.run (bar);
        for (int i = 0; i < Engine::kLayers; ++i)
        {
            t.run (loop - 2, 0.25f);
            t.e.tap();
            t.run (2, 0.25f);
        }
        t.run (loop, 0.0f);
        auto v = t.e.view();
        for (auto s : v.layers) CHECK (s == LayerState::loop);
        CHECK (Engine::nextCue (v) == Engine::NextCue::breakBar);
        t.e.tap();
        t.run (bar / 2, 0.0f);             // позиция была на сильной доле: брейк уже идёт
        CHECK (t.e.view().breakOn);
        CHECK (std::abs (t.l.back()) < 1e-6f);
        t.run (bar, 0.0f);
        CHECK (! t.e.view().breakOn);
        CHECK (std::abs (t.l.back() - 1.0f) < 1e-4f);
    }

    std::printf (failures ? "%d проверок не прошли\n" : "Все проверки прошли\n", failures);
    return failures ? 1 : 0;
}
