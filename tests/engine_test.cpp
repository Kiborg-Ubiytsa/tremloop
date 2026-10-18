// Проверки звукового ядра без звуковой карты и без JUCE.
// Сборка: цель tremoloop_engine_tests, запуск — ctest.
#include "audio/Engine.h"
#include "audio/LayerFx.h"
#include "game/Runner.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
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

    {   // задержка: вход ложится туда, где его играли, а не туда, где он дошёл до программы
        constexpr long R = 50, g = 300;
        Rig t;
        t.e.setLatency ((int) R);
        std::vector<float> out;
        auto step = [&] (float x) { float i = x, l = 0, r = 0; t.e.process (&i, &l, &r, 1); out.push_back (l); };
        t.e.start();
        for (long s = 0; s < bar; ++s) step (0.0f);                          // отсчёт
        for (long s = 0; s < loop; ++s) step (s == g + R ? 1.0f : 0.0f);    // удар на доле g доходит через R
        CHECK (t.v().layers[0] == LayerState::loop);
        out.clear();
        for (long s = 0; s < loop; ++s) step (s == R - 20 ? 1.0f : 0.0f);   // удар в самом конце квадрата — в хвост
        CHECK (std::abs (out[(size_t) g] - 1.0f) < 1e-6f);
        CHECK (std::abs (out[(size_t) (g + R)]) < 1e-6f);
        CHECK (std::abs (out[(size_t) (R - 20)]) < 1e-6f);                  // хвост не задел начало круга
        out.clear();
        for (long s = 0; s < loop; ++s) step (0.0f);
        CHECK (std::abs (out[(size_t) (loop - 20)] - 1.0f) < 1e-6f);
        CHECK (std::abs (out[(size_t) g] - 1.0f) < 1e-6f);
    }

    {   // задержка: второй слой, сыгранный под первый, ложится ровно на него — слои не разъезжаются
        constexpr long R = 50, g = 300;
        Rig t;
        t.e.setLatency ((int) R);
        std::vector<float> out;
        auto step = [&] (float x) { float i = x, l = 0, r = 0; t.e.process (&i, &l, &r, 1); out.push_back (l); };
        t.e.start();
        for (long s = 0; s < bar; ++s) step (0.0f);
        for (long s = 0; s < loop; ++s) step (s == g + R ? 1.0f : 0.0f);
        t.e.arm (Action::record, 1);
        // музыкант повторяет то, что слышит: слышит позже на задержку выхода, его звук приходит позже на задержку входа
        const long base = (long) out.size();
        for (long s = 0; s < loop + R; ++s)
        {
            const long back = (long) out.size() - R;
            step (back >= base ? out[(size_t) back] : 0.0f);
        }
        CHECK (t.v().layers[1] == LayerState::loop);
        for (long s = 0; s < loop - R; ++s) step (0.0f);
        out.clear();
        for (long s = 0; s < loop; ++s) step (0.0f);
        CHECK (std::abs (out[(size_t) g] - 2.0f) < 1e-6f);
        CHECK (std::abs (out[(size_t) (g + R)]) < 1e-6f);
        std::printf ("задержка %ld сэмплов: слои совпали, на доле %.1f, рядом %.1f\n", R, out[(size_t) g], out[(size_t) (g + R)]);
    }

    {   // без задержки и с ней запись длится ровно квадрат: замыкание вовремя
        Rig t;
        t.e.setLatency (40);
        t.e.start();
        t.run (bar + loop - 1, 0.25f);
        CHECK (t.v().layers[0] == LayerState::rec);
        t.run (1, 0.25f);
        CHECK (t.v().layers[0] == LayerState::loop);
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

    {   // стоп снаружи (смена песни): петля гаснет за 50 мс без щелчка, потом слои чистые
        Rig t (1);
        t.e.start();
        t.run (bar);
        t.run (loop, 0.25f);
        t.run (spb, 0.0f);
        CHECK (std::abs (t.l.back() - 0.25f) < 1e-6f);
        t.e.stop();
        t.run (20, 0.0f);
        CHECK (t.v().running);
        CHECK (t.l.back() > 0.05f && t.l.back() < 0.25f);
        t.run (40, 0.0f);
        CHECK (! t.v().running);
        CHECK (t.v().layers[0] == LayerState::empty);
        CHECK (std::abs (t.l.back()) < 1e-6f);
        t.e.start();
        t.run (1);
        CHECK (t.v().running && t.v().countIn);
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
    auto bassRig = [] (fx::Params p, double hzIn, double hzOut, const char* name, long lat = 0)
    {
        const double sr = 48000.0;
        Engine e { false };
        e.setMonitor (false); e.setMetronome (false); e.setCueSounds (false);
        e.prepare (sr);
        e.setLatency ((int) lat);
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
        run (lat, false, false);          // звук домры доходит до входа с опозданием
        run (q - lat, true, false);       // запись
        CHECK (e.view().layers[0] == LayerState::loop);
        const long head = std::max<long> (256, lat);
        run (lat, true, true);            // хвост: конец квадрата дописывается, слой уже звучит
        run (head - lat, false, true);    // первые миллисекунды после замыкания
        CHECK (e.view().fxState[0] == 2);
        captured.clear();
        run (q - head, false, true);      // первый же круг — обработанный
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
    {
        fx::Params p; p.kind = fx::Kind::bass; p.octave = -2; p.triangle = true;
        bassRig (p, 440.0, 110.0, "бас-треугольник, задержка 0,1 с", 4800);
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

    // ---------- мини-игра: в неё реально можно играть ----------
    {
        using game::Runner;
        using game::Kind;
        // бот: прыгает в точке frac окна, где прыжок спасает, и пригибается за lead секунд до пластинки на уровне головы
        auto play = [] (uint32_t seed, float seconds, bool randomTiming, float& minWindow, float& minGapRatio, int& late, int& ducks)
        {
            Runner r;
            r.reset (seed, 200.0f);   // самая узкая полоса: окно 1100×700
            r.press();
            size_t seen = 0;
            float lastBackWorld = -1e9f;
            while (r.time < seconds && r.state == Runner::State::running)
            {
                if (r.things.size() > seen)
                {
                    const auto& t = r.things.back();
                    const auto s = game::shape (t.kind);
                    const float frontWorld = t.x + r.distance;
                    if (s.jump) minWindow = std::min (minWindow, Runner::window (t.kind, r.speed));
                    if (! Runner::passable (t.kind, r.speed)) minWindow = -1.0f;
                    if (lastBackWorld > -1e8f)
                        minGapRatio = std::min (minGapRatio, (frontWorld - lastBackWorld) / Runner::minGap (r.speed));
                    lastBackWorld = frontWorld + s.w;
                }
                seen = r.things.size();
                bool wantDuck = false;
                for (const auto& t : r.things)
                {
                    const auto s = game::shape (t.kind);
                    if (t.x + s.w - 1.0f <= Runner::kPlayerX + Runner::kHitX0)
                        continue;   // уже позади
                    const float v = r.speed;
                    const float a = (t.x + 1.0f - (Runner::kPlayerX + Runner::kHitX1)) / v;
                    uint32_t h = (uint32_t) std::lround (t.x + r.distance) * 2654435761u;
                    h ^= h >> 15;
                    const float rnd = (float) (h % 1000) / 1000.0f;
                    if (s.jump)
                    {
                        if (r.onGround)
                        {
                            const float b = (t.x + s.w - 1.0f - (Runner::kPlayerX + Runner::kHitX0)) / v;
                            const float need = s.y + s.h - 1.0f - Runner::kHitY0;
                            const float above = Runner::kAirTime * std::sqrt (1.0f - need / Runner::kJumpHeight);
                            const float lo = b - (Runner::kAirTime + above) / 2.0f, hi = a - (Runner::kAirTime - above) / 2.0f;
                            const float frac = randomTiming ? 0.15f + 0.7f * rnd : 0.5f;
                            if (hi < 0.0f) ++late;   // окно ушло, пока был в воздухе — так быть не должно
                            if (lo + frac * (hi - lo) <= 0.0f) r.press();
                        }
                    }
                    else if (s.y < Runner::kHitY1)
                    {
                        const float lead = randomTiming ? 0.05f + 0.35f * rnd : 0.2f;
                        wantDuck = a <= lead;   // пригнуться заранее и держать, пока не пройдёт
                    }
                    break;
                }
                if (wantDuck != r.ducking && (r.onGround || wantDuck))
                {
                    if (wantDuck && ! r.ducking) ++ducks;
                    r.setDuck (wantDuck);
                }
                r.tick();
            }
            return r;
        };
        float minWindow = 9.0f, minGapRatio = 9.0f;
        int late = 0, died = 0, diedRandom = 0, ducks = 0;
        float shortest = 1e9f;
        for (uint32_t seed = 1; seed <= 150; ++seed)
        {
            const auto r = play (seed, 180.0f, false, minWindow, minGapRatio, late, ducks);
            if (r.state == Runner::State::over) ++died;
            shortest = std::min (shortest, r.time);
            const auto q = play (seed * 7919u, 180.0f, true, minWindow, minGapRatio, late, ducks);
            if (q.state == Runner::State::over) ++diedRandom;
        }
        std::printf ("игра: 300 забегов по 3 минуты, разбился бот посередине окна %d раз, в случайной точке окна %d раз;"
                     " пригибался %d раз; самое узкое окно прыжка %.0f мс, самый тесный промежуток %.2f от нужного\n",
                     died, diedRandom, ducks, minWindow * 1000.0f, minGapRatio);
        CHECK (died == 0 && diedRandom == 0);
        CHECK (late == 0);
        CHECK (ducks > 0);
        CHECK (minWindow >= Runner::kMinWindow);
        CHECK (minGapRatio >= 0.99f);
        CHECK (shortest >= 179.0f);

        // каждое препятствие на любой скорости, где оно появляется, проходится
        for (int k = 0; k < (int) Kind::count; ++k)
            for (float v = std::max (game::shape ((Kind) k).unlock, Runner::kSpeedMin); v <= Runner::kSpeedMax; v += 5.0f)
                CHECK (Runner::passable ((Kind) k, v));

        // присед работает: пластинка на уровне головы бьёт стоящего и пролетает над пригнувшимся
        for (int duck = 0; duck < 2; ++duck)
        {
            Runner r;
            r.reset (7, 200.0f);
            r.press();
            r.things = { { Kind::discMid, 60.0f } };
            if (duck) r.setDuck (true);
            for (int i = 0; i < 120 && r.state == Runner::State::running; ++i) r.tick();
            CHECK ((r.state == Runner::State::over) == (duck == 0));
        }

        // а стоять на месте нельзя: без прыжков Джанго разбивается
        Runner idle;
        idle.reset (42, 200.0f);
        idle.press();
        for (int i = 0; i < 120 * 30 && idle.state == Runner::State::running; ++i) idle.tick();
        CHECK (idle.state == Runner::State::over);
        CHECK (idle.crashes == 1);
    }

    std::printf (failures ? "%d проверок не прошли\n" : "Все проверки прошли\n", failures);
    return failures ? 1 : 0;
}
