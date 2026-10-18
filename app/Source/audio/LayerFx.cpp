#include "LayerFx.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace tl::fx
{
namespace
{
    constexpr double kPi = 3.14159265358979323846;

    /** Вход потока: k-й сэмпл от начала записи, по кругу петли. */
    struct Input
    {
        const float* src = nullptr;
        int64_t n = 1, start = 0;
        float operator() (int64_t k) const noexcept { return src[(start + k) % n]; }
    };

    float onePole (double hz, double sr) { return (float) (1.0 - std::exp (-2.0 * kPi * hz / sr)); }

    // ---------- высота тона: YIN по прореженному сигналу, кадр за кадром ----------
    struct Pitch
    {
        static constexpr int D = 4;          // прореживание: 48 кГц → 12 кГц
        static constexpr int hopD = 128;     // кадр ~10 мс: басу хватает
        int64_t hop = hopD * D;              // шаг кадра в исходных сэмплах
        int W = 0, tauMin = 2, tauMax = 0;
        double srd = 12000.0;
        float aDec = 0.0f, lp = 0.0f;
        int64_t pad = 0, fed = 0, frames = 0, framesCap = 0, qCap = 0;
        std::vector<float> xd, f0, amp, med, d, cm;

        void reset (double sr, int64_t total)
        {
            srd = sr / D;
            aDec = onePole (srd * 0.4, sr);
            W = (int) std::lround (srd * 0.042);                  // окно ~42 мс
            tauMin = std::max (2, (int) (srd / 1000.0));          // до 1 кГц
            tauMax = (int) (srd / 55.0);                          // от 55 Гц
            pad = W / 2 + 2;                                      // до начала записи — тишина
            framesCap = total / hop + 3;
            qCap = (framesCap - 1) * hopD + (W - W / 2) + tauMax + 1;
            xd.assign ((size_t) (pad + qCap + 4), 0.0f);
            f0.assign ((size_t) framesCap, 0.0f);
            amp.assign ((size_t) framesCap, 0.0f);
            med.assign ((size_t) framesCap, 0.0f);
            d.assign ((size_t) tauMax + 2, 0.0f);
            cm.assign ((size_t) tauMax + 2, 0.0f);
            lp = 0.0f;
            fed = frames = 0;
        }

        /** Сколько входа нужно сверх i, чтобы для сэмпла i был готов сглаженный кадр. */
        int64_t lookahead() const { return 2 * hop + (int64_t) D * ((W - W / 2) + tauMax + 2); }
        /** Кадр f сглажен (медиана по трём), когда посчитан кадр f + 1. */
        bool ready (int64_t f) const { return f + 1 < frames; }

        void feed (const Input& in, int64_t upTo)
        {
            upTo = std::min (upTo, qCap * D);
            for (; fed < upTo; ++fed)
            {
                lp += aDec * (in (fed) - lp);
                if (fed % D == D - 1)
                    xd[(size_t) (pad + fed / D)] = lp;
            }
            const int64_t q = fed / D;
            while (frames < framesCap)
            {
                const int64_t ws = frames * hopD - W / 2;
                if (ws + W + tauMax > q)
                    break;
                analyse (frames, xd.data() + pad + ws);
                if (frames >= 1)
                    med[(size_t) frames - 1] = median (frames - 1);
                ++frames;
            }
        }

        float median (int64_t f) const
        {
            const float c = f0[(size_t) f];
            if (c <= 0.0f) return 0.0f;
            if (f == 0) return c;
            float v[3] = { f0[(size_t) f - 1], c, f0[(size_t) f + 1] };
            std::sort (v, v + 3);
            return v[1] > 0.0f ? v[1] : c;   // убирает одиночные выбросы
        }

        void analyse (int64_t f, const float* fr)
        {
            double energy = 0.0;
            for (int j = 0; j < W; ++j) energy += (double) fr[j] * fr[j];
            amp[(size_t) f] = (float) std::sqrt (energy / W);
            f0[(size_t) f] = 0.0f;
            if (energy / W < 1e-7 || tauMax <= tauMin + 2)
                return;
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
                    return;   // шум или аккорд — тона нет
            }
            double tau = best;
            if (best > 1 && best < tauMax - 1)
            {
                const double y0 = cm[(size_t) best - 1], y1 = cm[(size_t) best], y2 = cm[(size_t) best + 1];
                const double den = y0 - 2 * y1 + y2;
                if (std::abs (den) > 1e-12) tau += 0.5 * (y0 - y2) / den;
            }
            f0[(size_t) f] = (float) (srd / tau);
        }
    };
}

struct Stream::Impl
{
    Params p;
    Grid g;
    Input in;
    int64_t n = 1, seamLen = 0, total = 0, out = 0;
    float* main = nullptr;
    float* seam = nullptr;

    void emit (int64_t k, float v) noexcept
    {
        if (k < n) main[(in.start + k) % n] = v;
        else if (k - n < seamLen) seam[k - n] = v;
    }

    // ---------- бас: треугольник приставки по высоте тона ----------
    Pitch pitch;
    double div = 4.0, phase = 0.0;
    float freq = 0.0f, ampS = 0.0f, glide = 0.0f, atk = 0.0f, rel = 0.0f, lpA = 0.0f, lpS = 0.0f;

    void triangle (int64_t available, int64_t budget)
    {
        pitch.feed (in, std::min (available, out + budget + pitch.lookahead()));
        const double sr = g.sampleRate;
        for (; out < total && budget > 0; ++out, --budget)
        {
            const int64_t f = out / pitch.hop;
            if (! pitch.ready (f))
                break;   // ждём вход
            const float f0 = pitch.med[(size_t) f];
            const float targetF = f0 > 0 ? (float) (f0 / div) : freq;
            const float targetA = f0 > 0 ? std::min (0.9f, pitch.amp[(size_t) f] * 2.1f) : 0.0f;
            freq += glide * (targetF - freq);
            ampS += (targetA > ampS ? atk : rel) * (targetA - ampS);
            phase += freq / sr;
            phase -= std::floor (phase);
            const float tri = 1.0f - 4.0f * (float) std::abs (phase - 0.5);
            const float stepped = std::floor ((tri + 1.0f) * 7.5f) / 7.5f - 1.0f;   // 16 ступенек
            lpS += lpA * (ampS * stepped - lpS);
            emit (out, lpS);
        }
    }

    // ---------- бас: честный сдвиг (растяжение ×r + WSOLA обратно) ----------
    int r = 4;
    int64_t hs = 512, N = 1024, delta = 512, grain = 0, prev = 0, mask = 0;
    std::vector<float> win, ring, ybuf;

    float y (int64_t j) const noexcept   // растянутый вход: тон ниже, длина ×r
    {
        const int64_t a = j / r;
        const float fr = (float) (j - a * r) / (float) r;
        return in (a) * (1.0f - fr) + in (a + 1) * fr;
    }

    void shift (int64_t available, int64_t budget)
    {
        auto corr = [this] (const float* x, const float* z)
        {
            float acc = 0.0f;
            for (int64_t k = 0; k < N; k += 4) acc += x[k] * z[k];
            return acc;
        };
        while (out < total && budget > 0)
        {
            const int64_t nominal = grain * hs * r;
            if ((nominal + delta + N) / r + 2 > available)
                break;   // ждём вход
            const int64_t lo = grain > 0 ? std::min (prev + hs, nominal - delta) : 0;
            const int64_t hi = nominal + delta + N;
            for (int64_t j = lo; j < hi; ++j) ybuf[(size_t) (j - lo)] = y (j);
            int64_t best = nominal;
            if (grain > 0)
            {
                const float* nat = ybuf.data() + (prev + hs - lo);
                const float* base = ybuf.data() + (nominal - lo);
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
            const float* src = ybuf.data() + (best - lo);
            const int64_t at = grain * hs;
            for (int64_t k = 0; k < N; ++k)
                ring[(size_t) ((at + k) & mask)] += win[(size_t) k] * src[k];
            prev = best;
            ++grain;
            // окна прошлого и этого зерна сложились — участок [at, at + hs) готов
            for (int64_t i = at; i < at + hs; ++i)
            {
                float& v = ring[(size_t) (i & mask)];
                lpS += lpA * (v - lpS);
                v = 0.0f;
                emit (i, lpS);
            }
            out = std::min (total, at + hs);
            budget -= hs;
        }
    }

    // ---------- помпа: срез низа и «чоп» ----------
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    float gate = 0.0f;

    void pompe (int64_t available, int64_t budget)
    {
        const int64_t spb = std::max<int64_t> (1, g.samplesPerBeat);
        const int bpb = std::max (1, g.beatsPerBar);
        for (; out < total && out < available && budget > 0; ++out, --budget)
        {
            const double x0 = in (out);
            const double v = b0 * x0 + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1; x1 = x0; y2 = y1; y1 = v;
            const int64_t pos = (in.start + out) % n;   // позиция в квадрате: сетка долей
            const int64_t beat = (pos / spb) % bpb;
            const double frac = (double) (pos % spb) / (double) spb;
            const bool open = (! p.chop24 || beat % 2 == 1) && frac < p.chopLength;
            const float target = open ? 1.0f : 0.0f;
            gate += (target > gate ? atk : rel) * (target - gate);
            emit (out, (float) v * gate * 1.15f);
        }
    }

    void copy (int64_t available, int64_t budget)
    {
        for (; out < total && out < available && budget > 0; ++out, --budget)
            emit (out, in (out));
    }
};

Stream::Stream() : impl (std::make_unique<Impl>()) {}
Stream::~Stream() = default;

void Stream::reset (const Params& p, const Grid& g, int64_t n, int64_t start, int64_t seamLen)
{
    auto& s = *impl;
    s.p = p;
    s.g = g;
    s.n = std::max<int64_t> (1, n);
    s.in = { nullptr, s.n, ((start % s.n) + s.n) % s.n };
    s.seamLen = std::clamp<int64_t> (seamLen, 0, s.n);
    s.total = s.n + s.seamLen;
    s.out = 0;
    s.lpS = 0.0f;
    const double sr = g.sampleRate;

    if (p.kind == Kind::bass && p.triangle)
    {
        s.pitch.reset (sr, s.total);
        s.div = std::pow (2.0, std::abs (p.octave));
        s.phase = 0.0;
        s.freq = s.ampS = 0.0f;
        s.glide = (float) (1.0 - std::exp (-1.0 / (sr * 0.004)));
        s.atk = (float) (1.0 - std::exp (-1.0 / (sr * 0.003)));
        s.rel = (float) (1.0 - std::exp (-1.0 / (sr * 0.040)));
        s.lpA = onePole (1800.0, sr);
    }
    else if (p.kind == Kind::bass)
    {
        s.r = 1 << std::min (2, std::abs (p.octave));
        const int64_t frames = std::max<int64_t> (2, (int64_t) std::llround ((double) s.n / (sr * 0.0107)));
        s.hs = std::max<int64_t> (64, s.n / frames);   // ~10 мс
        s.N = s.hs * 2;
        s.delta = s.hs;
        s.win.resize ((size_t) s.N);
        for (int64_t k = 0; k < s.N; ++k)
            s.win[(size_t) k] = (float) (0.5 - 0.5 * std::cos (2.0 * kPi * (double) k / (double) s.N));
        int64_t ringSize = 1;
        while (ringSize < 2 * s.N) ringSize <<= 1;
        s.ring.assign ((size_t) ringSize, 0.0f);
        s.mask = ringSize - 1;
        s.ybuf.assign ((size_t) (s.hs * (s.r + 4) + 16), 0.0f);
        s.grain = s.prev = 0;
        s.lpA = onePole (2500.0, sr);
    }
    else if (p.kind == Kind::pompe)
    {
        const double w0 = 2.0 * kPi * std::clamp ((double) p.highpassHz, 20.0, sr * 0.45) / sr;
        const double cs = std::cos (w0), alpha = std::sin (w0) / (2.0 * 0.7071);
        const double a0 = 1.0 + alpha;
        s.b0 = (1.0 + cs) / 2.0 / a0;
        s.b1 = -(1.0 + cs) / a0;
        s.b2 = s.b0;
        s.a1 = -2.0 * cs / a0;
        s.a2 = (1.0 - alpha) / a0;
        s.x1 = s.x2 = s.y1 = s.y2 = 0.0;
        s.atk = (float) (1.0 - std::exp (-1.0 / (sr * 0.0015)));
        s.rel = (float) (1.0 - std::exp (-1.0 / (sr * 0.012)));
        s.gate = 0.0f;
    }
}

int64_t Stream::pump (const float* src, int64_t available, float* main, float* seam, int64_t budget)
{
    auto& s = *impl;
    s.in.src = src;
    s.main = main;
    s.seam = seam;
    if (available >= s.n)
        available = std::numeric_limits<int64_t>::max() / 4;   // петля замкнулась: вход идёт по кругу
    if (s.p.kind == Kind::bass && s.p.triangle) s.triangle (available, budget);
    else if (s.p.kind == Kind::bass) s.shift (available, budget);
    else if (s.p.kind == Kind::pompe) s.pompe (available, budget);
    else s.copy (available, budget);
    return s.out;
}

int64_t Stream::produced() const noexcept { return impl->out; }
bool Stream::finished() const noexcept { return impl->out >= impl->total; }

void blendSeam (float* seam, const float* main, int64_t n, int64_t start, int64_t seamLen, int64_t fadeLen)
{
    if (seamLen <= 0 || n <= 0)
        return;
    fadeLen = std::clamp<int64_t> (fadeLen, 1, seamLen);
    const int64_t from = seamLen - fadeLen;
    for (int64_t o = from; o < seamLen; ++o)
    {
        const float t = (float) (o - from + 1) / (float) fadeLen;
        seam[o] = seam[o] * (1.0f - t) + main[(start + o) % n] * t;
    }
}

void process (const Params& p, const Grid& g, const float* in, float* out, int64_t n)
{
    if (n <= 0)
        return;
    // первый круг прогревает обработку, второй — начисто: конец петли переходит в начало без щелчка
    Stream s;
    s.reset (p, g, n, 0, n);
    std::vector<float> first ((size_t) n);
    while (! s.finished())
        s.pump (in, n, first.data(), out, 1 << 16);
}

double medianPitch (const float* x, int64_t n, double sr)
{
    if (n <= 0)
        return 0.0;
    Pitch t;
    t.reset (sr, n);
    t.feed ({ x, n, 0 }, n);
    std::vector<float> v;
    for (int64_t f = 0; f < t.frames; ++f)
        if (t.f0[(size_t) f] > 0) v.push_back (t.f0[(size_t) f]);
    if (v.empty()) return 0.0;
    std::nth_element (v.begin(), v.begin() + (long) v.size() / 2, v.end());
    return v[v.size() / 2];
}
} // namespace tl::fx
