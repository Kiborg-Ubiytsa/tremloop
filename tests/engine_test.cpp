// Проверки звукового ядра без звуковой карты и без JUCE.
// Сборка: цель tremoloop_engine_tests, запуск — ctest.
#include "audio/Engine.h"
#include "audio/LayerFx.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

using namespace tl;

static int failures = 0;
#define CHECK(cond)                                                                                  \
    do {                                                                                             \
        if (! (cond)) { std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++failures; }   \
    } while (0)

// 1000 Гц, 180 bpm → доля 333 сэмпла, такт 1332, квадрат из 2 тактов = 2664
static constexpr long spb = 333, bar = 4 * spb, loop = 2 * bar;

struct Rig
{
    Engine e { false };
    std::vector<float> in, l, r;
    explicit Rig (int layers = 4, SongConfig c = {})
    {
        c.bpm = 180.0; c.bars = 2; c.beatsPerBar = 4; c.layers = layers;
        e.setMonitor (false); e.setMetronome (false); e.setCueSounds (false);
        e.prepare (1000.0);
        e.configure (c);
    }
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
    void runSine (long n, double hz, double sr, long& t)
    {
        while (n > 0)
        {
            const int b = (int) std::min<long> (64, n);
            in.resize ((size_t) b); l.assign ((size_t) b, 0); r.assign ((size_t) b, 0);
            for (int i = 0; i < b; ++i, ++t) in[(size_t) i] = 0.5f * (float) std::sin (2 * M_PI * hz * (double) t / sr);
            e.process (in.data(), l.data(), r.data(), b);
            n -= b;
        }
    }
    Engine::View v() const { return e.view(); }
};

int main()
{
    {   // старт: такт отсчёта, потом сразу запись первого слоя, через квадрат — петля
        Rig t;
        t.e.start();
        t.run (1);
        CHECK (t.v().running && t.v().countIn);
        t.run (bar);
        CHECK (! t.v().countIn);
        CHECK (t.v().layers[0] == LayerState::rec);
        t.run (loop - 1, 0.5f);
        CHECK (t.v().layers[0] == LayerState::loop);
        t.run (100, 0.0f);
        CHECK (std::abs (t.l.back() - 0.5f) < 1e-6f);
        CHECK (t.v().executed == Action::record);
    }

    {   // запись на взводе во время записи: следующий слой стартует ровно в момент замыкания
        Rig t;
        t.e.start();
        t.run (bar + 10);
        t.e.arm (Action::record, 1);
        t.run (1);
        CHECK (t.v().pending == Action::record);
        t.run (loop);
        CHECK (t.v().layers[0] == LayerState::loop);
        CHECK (t.v().layers[1] == LayerState::rec);
        CHECK (t.v().pending == Action::none);
    }

    {   // на петле реплика ждёт сильной доли
        Rig t;
        t.e.start();
        t.run (bar + loop + spb);
        t.e.arm (Action::record, 1);
        t.run (spb);
        CHECK (t.v().layers[1] == LayerState::empty);
        t.run (3 * spb);
        CHECK (t.v().layers[1] == LayerState::rec);
    }

    {   // назад: отменить запись, снять реплику, снять слой, стоп
        Rig t;
        t.e.start();
        t.run (bar + loop + 5);
        t.e.arm (Action::record, 1);
        t.run (bar);
        CHECK (t.v().layers[1] == LayerState::rec);
        t.e.back(); t.run (1);
        CHECK (t.v().layers[1] == LayerState::empty);
        t.e.arm (Action::record, 1); t.run (1);
        t.e.back(); t.run (1);
        CHECK (t.v().pending == Action::none);
        t.e.back(); t.run (1);
        CHECK (t.v().layers[0] == LayerState::empty);
        CHECK (t.v().running);
        t.e.back(); t.run (1);
        CHECK (! t.v().running);
    }

    {   // брейк: на сильную долю, петля молчит ровно такт
        Rig t (1);
        t.e.start();
        t.run (bar);
        t.run (loop, 0.25f);
        t.run (spb, 0.0f);
        t.e.arm (Action::breakBar);
        t.run (3 * spb + bar / 2, 0.0f);
        CHECK (t.v().breakOn);
        CHECK (std::abs (t.l.back()) < 1e-6f);
        t.run (bar, 0.0f);
        CHECK (! t.v().breakOn);
        CHECK (std::abs (t.l.back() - 0.25f) < 1e-6f);
    }

    {   // финал: ждёт конца квадрата, две доли затухания, стоп, слои очищены
        Rig t (1);
        t.e.start();
        t.run (bar);
        t.run (loop, 0.25f);
        t.run (spb, 0.0f);
        t.e.arm (Action::finale);
        t.run (bar, 0.0f);
        CHECK (t.v().running && ! t.v().finaleOn);   // ещё не конец квадрата
        t.run (loop - bar - spb + 10, 0.0f);
        CHECK (t.v().finaleOn);
        CHECK (t.l.back() < 0.25f && t.l.back() > 0.0f);
        t.run (2 * spb, 0.0f);
        CHECK (! t.v().running);
        CHECK (t.v().executed == Action::finale);
        CHECK (t.v().layers[0] == LayerState::empty);
    }

    {   // сценарий песни
        Engine::View v;
        v.songLayers = 2;
        CHECK (nextStep (v, false, false).step == Step::start);
        CHECK (nextStep (v, false, true).step == Step::nextSong);
        v.running = true;
        v.layers[0] = LayerState::rec;
        auto s = nextStep (v, false, false);
        CHECK (s.step == Step::record && s.layer == 1 && s.afterClose);
        v.layers[0] = LayerState::loop; v.layers[1] = LayerState::loop;
        CHECK (nextStep (v, false, false).step == Step::breakBar);
        CHECK (nextStep (v, true, false).step == Step::finale);
        v.layers[1] = LayerState::empty;   // сняли слой после брейка — снова запись
        CHECK (nextStep (v, false, false).step == Step::record);
    }

    // бас: обработка идёт во время записи — слой звучит обработанным сразу после замыкания
    auto bassRig = [] (fx::Params p, double hzIn, double hzOut, const char* name)
    {
        const double sr = 48000.0;
        Engine e { false };
        e.setMonitor (false); e.setMetronome (false); e.setCueSounds (false);
        e.prepare (sr);
        SongConfig c; c.bpm = 240.0; c.bars = 1; c.beatsPerBar = 4; c.layers = 1;
        c.fx[0] = p;
        e.configure (c);
        std::vector<float> in (256), l (256), r (256), captured;
        long t = 0;
        auto run = [&] (long n, bool sine, bool capture)
        {
            while (n > 0)
            {
                const int b = (int) std::min<long> (256, n);
                for (int i = 0; i < b; ++i, ++t) in[(size_t) i] = sine ? 0.5f * (float) std::sin (2 * M_PI * hzIn * (double) t / sr) : 0.0f;
                e.process (in.data(), l.data(), r.data(), b);
                e.pumpJobs();             // фоновый поток: забирает записанное после каждого блока
                if (capture) captured.insert (captured.end(), l.begin(), l.begin() + b);
                n -= b;
            }
        };
        const long q = (long) sr;         // такт 4/4 на 240 bpm = 1 с
        e.start();
        run (q, false, false);            // отсчёт
        run (q, true, false);             // запись
        CHECK (e.view().layers[0] == LayerState::loop);
        run (256, false, true);           // первые миллисекунды после замыкания
        CHECK (e.view().fxState[0] == 2);
        captured.clear();
        run (q - 256, false, true);       // первый же круг — обработанный
        const double f1 = fx::medianPitch (captured.data(), (int64_t) captured.size(), sr);
        std::printf ("%s, первый круг: %.1f Гц\n", name, f1);
        CHECK (std::abs (f1 - hzOut) < hzOut * 0.04);
        // второй круг: начало из стыка, переход через конец петли без щелчка
        const float lastOfFirst = captured.back();
        captured.clear();
        run (q, false, true);
        CHECK (e.view().fxState[0] == 2);
        float jump = std::abs (captured[0] - lastOfFirst), maxStep = 0.0f;
        for (size_t i = 1; i < captured.size(); ++i) maxStep = std::max (maxStep, std::abs (captured[i] - captured[i - 1]));
        std::printf ("%s, стык: скачок %.4f, обычный шаг до %.4f\n", name, jump, maxStep);
        CHECK (jump <= maxStep * 1.5f + 1e-4f);
        const double f2 = fx::medianPitch (captured.data(), (int64_t) captured.size(), sr);
        CHECK (std::abs (f2 - hzOut) < hzOut * 0.04);
    };
    {
        fx::Params p; p.kind = fx::Kind::bass; p.octave = -2; p.triangle = true;
        bassRig (p, 440.0, 110.0, "бас-треугольник");
    }
    {
        fx::Params p; p.kind = fx::Kind::bass; p.octave = -1; p.triangle = false;
        bassRig (p, 440.0, 220.0, "бас-сдвиг");
    }

    {   // отменили запись слоя с обработкой — тот же слой пишется заново и обрабатывается
        const double sr = 48000.0;
        Engine e { false };
        e.setMonitor (false); e.setMetronome (false); e.setCueSounds (false);
        e.prepare (sr);
        SongConfig c; c.bpm = 240.0; c.bars = 1; c.beatsPerBar = 4; c.layers = 1;
        c.fx[0].kind = fx::Kind::pompe;
        e.configure (c);
        std::vector<float> in (256, 0.3f), l (256), r (256);
        auto run = [&] (long n) { for (; n > 0; n -= 256) { e.process (in.data(), l.data(), r.data(), 256); e.pumpJobs(); } };
        e.start();
        run (48000 + 12000);
        CHECK (e.view().layers[0] == LayerState::rec);
        e.back();
        run (256);
        CHECK (e.view().layers[0] == LayerState::empty);
        e.arm (Action::record, 0);
        run (48000);
        CHECK (e.view().layers[0] == LayerState::rec);
        run (48000);
        CHECK (e.view().layers[0] == LayerState::loop);
        CHECK (e.view().fxState[0] == 2);
    }

    {   // сколько стоит обработка: квадрат 8 тактов на 180 bpm
        const double sr = 48000.0;
        const int64_t s = 16000, n = s * 32;
        std::vector<float> x ((size_t) n), y ((size_t) n);
        for (int64_t i = 0; i < n; ++i) x[(size_t) i] = 0.4f * (float) std::sin (2 * M_PI * 220.0 * (double) i / sr);
        for (int tri = 1; tri >= 0; --tri)
        {
            fx::Params p; p.kind = fx::Kind::bass; p.triangle = tri == 1;
            const auto t0 = std::chrono::steady_clock::now();
            fx::process (p, { sr, s, 4 }, x.data(), y.data(), n);
            const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / 2.0;
            std::printf ("%s: %.0f мс на %.1f с петли (%.0f× быстрее звука)\n", tri ? "треугольник" : "сдвиг", ms, (double) n / sr, (double) n / sr * 1000.0 / ms);
        }
    }

    {   // помпа: аккорд звучит только в начале 2-й и 4-й доли
        const double sr = 8000.0;
        const int64_t s = 4000, n = s * 4;
        std::vector<float> x ((size_t) n), y ((size_t) n);
        for (int64_t i = 0; i < n; ++i) x[(size_t) i] = 0.5f * (float) std::sin (2 * M_PI * 700.0 * (double) i / sr);
        fx::Params p; p.kind = fx::Kind::pompe;
        fx::process (p, { sr, s, 4 }, x.data(), y.data(), n);
        auto rms = [&] (int64_t a, int64_t b) { double acc = 0; for (int64_t i = a; i < b; ++i) acc += y[(size_t) i] * y[(size_t) i]; return std::sqrt (acc / (double) (b - a)); };
        CHECK (rms (200, s - 200) < 0.01);
        CHECK (rms (s + 100, s + 1400) > 0.3);
        CHECK (rms (s + 2000, 2 * s - 100) < 0.01);
        CHECK (rms (3 * s + 100, 3 * s + 1400) > 0.3);
    }

    {   // своя музыка интро: играет с частотой файла, гаснет по stopClip, заменяется на ходу
        Rig t;
        auto c = std::make_unique<Clip>();
        c->sampleRate = 500.0;                       // файл вдвое медленнее звука: каждый сэмпл — на два
        for (int i = 0; i < 1000; ++i) { c->left.push_back (0.25f); c->right.push_back (-0.25f); }
        t.e.setClip (std::move (c));
        t.run (64);
        t.e.playClip();
        t.run (64);
        CHECK (t.v().clipPlaying);
        CHECK (std::abs (t.l.back() - 0.25f) < 1e-6f && std::abs (t.r.back() + 0.25f) < 1e-6f);
        t.run (1800);                                // 1000 сэмплов файла = 2000 сэмплов звука
        CHECK (t.v().clipPlaying);
        t.run (300);
        CHECK (! t.v().clipPlaying);
        t.e.playClip();
        t.run (64);
        t.e.stopClip();                              // гаснет за 0,4 с = 400 сэмплов
        t.run (200);
        CHECK (t.l.back() > 0.0f && t.l.back() < 0.2f);
        t.run (256);
        CHECK (! t.v().clipPlaying);
        t.e.collectGarbage();
        t.e.setClip (std::make_unique<Clip>());      // пустой — своей музыки нет
        t.run (64);
        t.e.collectGarbage();
        t.e.playClip();
        t.run (64);
        CHECK (! t.v().clipPlaying);
    }

    {   // сигналы и джингл звучат
        Chip chip;
        chip.prepare (48000.0);
        chip.trigger (Cue::jingle);
        double e = 0;
        for (int i = 0; i < 48000; ++i) { const float v = chip.next(); e += v * v; }
        CHECK (e > 10.0);
        CHECK (chip.musicPlaying());
        CHECK (Chip::score (Cue::jingle).length > 5.0f);
    }

    std::printf (failures ? "%d проверок не прошли\n" : "Все проверки прошли\n", failures);
    return failures ? 1 : 0;
}
