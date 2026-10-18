#include "LayerFx.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace tl::fx
{
namespace
{
    constexpr double kPi = 3.14159265358979323846;

    // ---------- высота тона: YIN по прореженному сигналу ----------
    struct Track
    {
        std::vector<float> f0, amp;   // по кадрам; f0 == 0 — тона нет
        int64_t hop = 256;            // шаг кадра в исходных сэмплах
    };

    Track trackPitch (const float* in, int64_t n, double sr)
    {
        constexpr int D = 4;                 // прореживание: 48 кГц → 12 кГц
        const double srd = sr / D;
        const int64_t nd = std::max<int64_t> (1, n / D);
        std::vector<float> x ((size_t) nd);

        // однополюсный фильтр перед прореживанием; первый проход по хвосту — для замкнутости петли
        const float a = (float) (1.0 - std::exp (-2.0 * kPi * (srd * 0.4) / sr));
        float lp = 0.0f;
        for (int64_t i = std::max<int64_t> (0, n - 2048); i < n; ++i) lp += a * (in[i] - lp);
        for (int64_t i = 0; i < nd * D; ++i)
        {
            lp += a * (in[i] - lp);
            if (i % D == D - 1) x[(size_t) (i / D)] = lp;
        }

        const int W = (int) std::lround (srd * 0.042);                  // окно ~42 мс
        const int tauMin = std::max (2, (int) (srd / 1000.0));          // до 1 кГц
        const int tauMax = std::min ((int) (srd / 55.0), (int) nd / 2); // от 55 Гц
        const int hopD = 128;   // кадр ~10 мс: басу хватает
        Track t;
        t.hop = (int64_t) hopD * D;
        const int64_t frames = std::max<int64_t> (1, nd / hopD);
        t.f0.assign ((size_t) frames, 0.0f);
        t.amp.assign ((size_t) frames, 0.0f);
        if (tauMax <= tauMin + 2)
            return t;

        std::vector<float> d ((size_t) tauMax + 2), cm ((size_t) tauMax + 2);
        // петля, развёрнутая с запасом с обеих сторон: во внутреннем цикле без деления по модулю
        const int64_t pad = W + tauMax + 2;
        std::vector<float> xe ((size_t) (nd + 2 * pad));
        for (int64_t i = 0; i < nd + 2 * pad; ++i) xe[(size_t) i] = x[(size_t) ((((i - pad) % nd) + nd) % nd)];
        for (int64_t f = 0; f < frames; ++f)
        {
            const float* fr = xe.data() + (f * hopD - W / 2 + pad);
            double energy = 0.0;
            for (int j = 0; j < W; ++j) energy += (double) fr[j] * fr[j];
            t.amp[(size_t) f] = (float) std::sqrt (energy / W);
            if (energy / W < 1e-7)
                continue;
            for (int tau = 1; tau <= tauMax; ++tau)
            {
                float acc = 0.0f;
                const float* sh = fr + tau;
                for (int j = 0; j < W; ++j)
                {
                    const float diff = fr[j] - sh[j];
                    acc += diff * diff;
                }
                d[(size_t) tau] = acc;
            }
            double running = 0.0;
            cm[0] = 1.0f;
            for (int tau = 1; tau <= tauMax; ++tau)
            {
                running += d[(size_t) tau];
                cm[(size_t) tau] = running > 0 ? (float) (d[(size_t) tau] * tau / running) : 1.0f;
            }
            int best = -1;
            for (int tau = tauMin; tau < tauMax; ++tau)
            {
                if (cm[(size_t) tau] < 0.15f)
                {
                    while (tau + 1 < tauMax && cm[(size_t) tau + 1] < cm[(size_t) tau]) ++tau;
                    best = tau;
                    break;
                }
            }
            if (best < 0)
            {
                best = tauMin;
                for (int tau = tauMin; tau < tauMax; ++tau)
                    if (cm[(size_t) tau] < cm[(size_t) best]) best = tau;
                if (cm[(size_t) best] > 0.3f)
                    continue;   // шум или аккорд — тона нет
            }
            double tau = best;
            if (best > 1 && best < tauMax - 1)
            {
                const double y0 = cm[(size_t) best - 1], y1 = cm[(size_t) best], y2 = cm[(size_t) best + 1];
                const double den = y0 - 2 * y1 + y2;
                if (std::abs (den) > 1e-12) tau += 0.5 * (y0 - y2) / den;
            }
            t.f0[(size_t) f] = (float) (srd / tau);
        }

        // медиана по трём кадрам убирает одиночные выбросы
        std::vector<float> m (t.f0);
        for (size_t f = 1; f + 1 < m.size(); ++f)
        {
            float v[3] = { t.f0[f - 1], t.f0[f], t.f0[f + 1] };
            std::sort (v, v + 3);
            if (t.f0[f] > 0) m[f] = v[1] > 0 ? v[1] : t.f0[f];
        }
        t.f0.swap (m);
        return t;
    }

    void onePoleLowpass (float* x, int64_t n, double sr, double hz)
    {
        const float a = (float) (1.0 - std::exp (-2.0 * kPi * hz / sr));
        float s = 0.0f;
        for (int pass = 0; pass < 2; ++pass)   // второй проход — уже с «прогретым» хвостом
            for (int64_t i = 0; i < n; ++i)
            {
                s += a * (x[i] - s);
                if (pass == 1) x[i] = s;
            }
    }

    // ---------- бас: треугольник приставки по высоте тона ----------
    void bassTriangle (const Params& p, const Grid& g, const float* in, float* out, int64_t n)
    {
        const auto t = trackPitch (in, n, g.sampleRate);
        const double div = std::pow (2.0, std::abs (p.octave));
        const double sr = g.sampleRate;
        const float glide = (float) (1.0 - std::exp (-1.0 / (sr * 0.004)));
        const float atk = (float) (1.0 - std::exp (-1.0 / (sr * 0.003)));
        const float rel = (float) (1.0 - std::exp (-1.0 / (sr * 0.040)));
        const int64_t frames = (int64_t) t.f0.size();
        double phase = 0.0;
        float freq = 0.0f, amp = 0.0f;
        for (int pass = 0; pass < 2; ++pass)
        {
            for (int64_t i = 0; i < n; ++i)
            {
                const int64_t f = std::min (frames - 1, i / t.hop);
                const float f0 = t.f0[(size_t) f];
                const float targetF = f0 > 0 ? (float) (f0 / div) : freq;
                const float targetA = f0 > 0 ? std::min (0.9f, t.amp[(size_t) f] * 2.1f) : 0.0f;
                freq += glide * (targetF - freq);
                amp += (targetA > amp ? atk : rel) * (targetA - amp);
                phase += freq / sr;
                phase -= std::floor (phase);
                const float tri = 1.0f - 4.0f * (float) std::abs (phase - 0.5);
                const float stepped = std::floor ((tri + 1.0f) * 7.5f) / 7.5f - 1.0f;   // 16 ступенек
                if (pass == 1) out[i] = amp * stepped;
            }
        }
        onePoleLowpass (out, n, sr, 1800.0);
    }

    // ---------- бас: честный сдвиг (растяжение + WSOLA обратно) ----------
    void bassShift (const Params& p, const Grid& g, const float* in, float* out, int64_t n)
    {
        const int r = 1 << std::min (2, std::abs (p.octave));
        const int64_t yn = n * r;
        std::vector<float> y ((size_t) yn);
        for (int64_t i = 0; i < yn; ++i)
        {
            const double src = (double) i / r;
            const int64_t a = (int64_t) src;
            const float fr = (float) (src - (double) a);
            y[(size_t) i] = in[a % n] * (1.0f - fr) + in[(a + 1) % n] * fr;   // замедление: тон ниже, длина ×r
        }
        // шаг синтеза делит петлю нацело — сумма окон ровно 1 и на стыке петли
        const int64_t frames = std::max<int64_t> (2, (int64_t) std::llround ((double) n / (g.sampleRate * 0.0107)));
        const int64_t hs = std::max<int64_t> (64, n / frames);
        const int64_t N = hs * 2, delta = hs;
        std::vector<float> w ((size_t) N);
        for (int64_t k = 0; k < N; ++k) w[(size_t) k] = (float) (0.5 - 0.5 * std::cos (2.0 * kPi * (double) k / (double) N));
        std::fill (out, out + n, 0.0f);
        // развёрнутая с запасом копия: индексы от −pad до yn + pad без деления по модулю
        const int64_t pad = N + 2 * delta + 16;
        std::vector<float> ye ((size_t) (yn + 2 * pad));
        for (int64_t i = 0; i < yn + 2 * pad; ++i) ye[(size_t) i] = y[(size_t) ((((i - pad) % yn) + yn) % yn)];
        auto wrapY = [&] (int64_t i) { return (((i % yn) + yn) % yn) + pad; };   // позиция начала окна в ye
        auto corr = [&] (const float* a, const float* b)
        {
            float acc = 0.0f;
            for (int64_t k = 0; k < N; k += 4) acc += a[k] * b[k];
            return acc;
        };
        int64_t prev = 0;
        const int64_t count = n / hs;
        for (int64_t m = 0; m < count; ++m)
        {
            const int64_t nominal = m * hs * r;
            int64_t best = nominal;
            if (m > 0)
            {
                const float* nat = ye.data() + wrapY (prev + hs);
                const float* base = ye.data() + wrapY (nominal) ;
                // грубо с шагом 8, потом точно ±7 вокруг лучшего
                float bestScore = -1e30f;
                int64_t bestD = 0;
                for (int64_t dd = -delta; dd <= delta; dd += 8)
                {
                    const float sc = corr (nat, base + dd);
                    if (sc > bestScore) { bestScore = sc; bestD = dd; }
                }
                const int64_t c0 = bestD;
                for (int64_t dd = std::max (-delta, c0 - 7); dd <= std::min (delta, c0 + 7); ++dd)
                {
                    const float sc = corr (nat, base + dd);
                    if (sc > bestScore) { bestScore = sc; bestD = dd; }
                }
                best = nominal + bestD;
            }
            const float* src = ye.data() + wrapY (best);
            for (int64_t k = 0; k < N; ++k)
                out[(m * hs + k) % n] += w[(size_t) k] * src[k];
            prev = best;
        }
        onePoleLowpass (out, n, g.sampleRate, 2500.0);
    }

    // ---------- помпа: срез низа и «чоп» ----------
    void pompe (const Params& p, const Grid& g, const float* in, float* out, int64_t n)
    {
        const double sr = g.sampleRate;
        const double w0 = 2.0 * kPi * std::clamp ((double) p.highpassHz, 20.0, sr * 0.45) / sr;
        const double cs = std::cos (w0), alpha = std::sin (w0) / (2.0 * 0.7071);
        const double a0 = 1.0 + alpha;
        const double b0 = (1.0 + cs) / 2.0 / a0, b1 = -(1.0 + cs) / a0, b2 = b0, a1 = -2.0 * cs / a0, a2 = (1.0 - alpha) / a0;
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        const float atk = (float) (1.0 - std::exp (-1.0 / (sr * 0.0015)));
        const float rel = (float) (1.0 - std::exp (-1.0 / (sr * 0.012)));
        float gate = 0.0f;
        const int64_t spb = std::max<int64_t> (1, g.samplesPerBeat);
        for (int pass = 0; pass < 2; ++pass)
        {
            for (int64_t i = 0; i < n; ++i)
            {
                const double x0 = in[i];
                const double v = b0 * x0 + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
                x2 = x1; x1 = x0; y2 = y1; y1 = v;
                const int64_t beat = (i / spb) % std::max (1, g.beatsPerBar);
                const double frac = (double) (i % spb) / (double) spb;
                const bool open = (! p.chop24 || beat % 2 == 1) && frac < p.chopLength;
                const float target = open ? 1.0f : 0.0f;
                gate += (target > gate ? atk : rel) * (target - gate);
                if (pass == 1) out[i] = (float) v * gate * 1.15f;
            }
        }
    }
}

void process (const Params& p, const Grid& g, const float* in, float* out, int64_t n)
{
    if (n <= 0)
        return;
    switch (p.kind)
    {
        case Kind::bass:
            if (p.triangle) bassTriangle (p, g, in, out, n);
            else bassShift (p, g, in, out, n);
            break;
        case Kind::pompe:
            pompe (p, g, in, out, n);
            break;
        default:
            std::copy (in, in + n, out);
    }
}

double medianPitch (const float* x, int64_t n, double sr)
{
    const auto t = trackPitch (x, n, sr);
    std::vector<float> v;
    for (auto f : t.f0) if (f > 0) v.push_back (f);
    if (v.empty()) return 0.0;
    std::nth_element (v.begin(), v.begin() + (long) v.size() / 2, v.end());
    return v[v.size() / 2];
}
} // namespace tl::fx
