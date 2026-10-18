#include "Chip.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace tl
{
namespace
{
    // Короткие сигналы
    constexpr ChipNote countNotes[] = { { 0.0f, 0.040f, 0, 72, 0.55f, 0.500f } };
    constexpr ChipNote countOneNotes[] = { { 0.0f, 0.040f, 0, 84, 0.60f, 0.500f } };
    constexpr ChipNote metroNotes[] = { { 0.0f, 0.030f, 0, 72, 0.35f, 0.250f } };
    constexpr ChipNote metroOneNotes[] = { { 0.0f, 0.035f, 0, 84, 0.40f, 0.250f } };
    constexpr ChipNote armedNotes[] = { { 0.0f, 0.045f, 0, 79, 0.40f, 0.125f }, { 0.05f, 0.045f, 0, 84, 0.40f, 0.125f } };
    constexpr ChipNote recNotes[] = { { 0.0f, 0.034f, 0, 72, 0.45f, 0.25f }, { 0.035f, 0.034f, 0, 76, 0.45f, 0.25f },
                                      { 0.070f, 0.034f, 0, 79, 0.45f, 0.25f } };
    constexpr ChipNote closedNotes[] = { { 0.0f, 0.16f, 2, 60, 0.90f, 0.5f }, { 0.0f, 0.06f, 0, 84, 0.30f, 0.125f } };
    constexpr ChipNote undoNotes[] = { { 0.0f, 0.044f, 0, 79, 0.40f, 0.125f }, { 0.045f, 0.044f, 0, 76, 0.40f, 0.125f },
                                       { 0.090f, 0.044f, 0, 72, 0.40f, 0.125f } };
    constexpr ChipNote brkNotes[] = { { 0.0f, 0.06f, 3, 96, 0.45f, 0.5f } };
    constexpr ChipNote finNotes[] = { { 0.0f, 0.60f, 2, 57, 0.90f, 0.5f },
                                      { 0.00f, 0.065f, 0, 69, 0.45f, 0.25f }, { 0.07f, 0.065f, 0, 72, 0.45f, 0.25f },
                                      { 0.14f, 0.065f, 0, 76, 0.45f, 0.25f }, { 0.21f, 0.065f, 0, 78, 0.45f, 0.25f },
                                      { 0.28f, 0.300f, 0, 81, 0.45f, 0.25f } };
    constexpr ChipNote errorNotes[] = { { 0.0f, 0.08f, 0, 45, 0.40f, 0.5f }, { 0.12f, 0.08f, 0, 45, 0.40f, 0.5f } };
    constexpr ChipNote talkNotes[] = { { 0.0f, 0.030f, 0, 74, 0.26f, 0.250f } };
    constexpr ChipNote talk2Notes[] = { { 0.0f, 0.030f, 0, 79, 0.26f, 0.250f } };

    // «Бегом на джем»
    constexpr ChipNote jumpNotes[] = { { 0.0f, 0.030f, 0, 67, 0.32f, 0.250f }, { 0.030f, 0.050f, 0, 74, 0.32f, 0.250f } };
    constexpr ChipNote coinNotes[] = { { 0.0f, 0.040f, 0, 88, 0.30f, 0.125f }, { 0.045f, 0.090f, 0, 93, 0.30f, 0.125f } };
    constexpr ChipNote pointNotes[] = { { 0.0f, 0.050f, 0, 81, 0.35f, 0.250f }, { 0.060f, 0.050f, 0, 85, 0.35f, 0.250f },
                                        { 0.120f, 0.120f, 0, 88, 0.35f, 0.250f } };
    constexpr ChipNote crashNotes[] = { { 0.0f, 0.180f, 3, 60, 0.50f, 0.5f }, { 0.0f, 0.120f, 2, 45, 0.90f, 0.5f },
                                        { 0.120f, 0.200f, 2, 40, 0.90f, 0.5f } };

    // Джингл интро: свой мотив в цыганском духе (не цитата), 180 bpm, свинг 2:1.
    // Ла помп: треугольник на 1 и 3, «чоп» второго пульса и щётка шумом на 2 и 4; финал — Am6 и тремоло.
    constexpr ChipNote jingleNotes[] = {
        { 0.0000f, 0.2000f, 0, 81, 0.55f, 0.250f },
        { 0.0000f, 0.2833f, 2, 45, 0.90f, 0.500f },
        { 0.2222f, 0.1000f, 0, 80, 0.55f, 0.250f },
        { 0.3333f, 0.2000f, 0, 81, 0.55f, 0.250f },
        { 0.3333f, 0.0900f, 1, 60, 0.28f, 0.125f },
        { 0.3333f, 0.0350f, 3, 96, 0.18f, 0.500f },
        { 0.3513f, 0.0900f, 1, 64, 0.28f, 0.125f },
        { 0.3693f, 0.0900f, 1, 66, 0.28f, 0.125f },
        { 0.5556f, 0.1000f, 0, 76, 0.55f, 0.250f },
        { 0.6667f, 0.2833f, 2, 40, 0.90f, 0.500f },
        { 0.6667f, 0.2000f, 0, 72, 0.55f, 0.250f },
        { 0.8889f, 0.1000f, 0, 76, 0.55f, 0.250f },
        { 1.0000f, 0.2000f, 0, 78, 0.55f, 0.250f },
        { 1.0000f, 0.0900f, 1, 60, 0.28f, 0.125f },
        { 1.0000f, 0.0350f, 3, 96, 0.18f, 0.500f },
        { 1.0180f, 0.0900f, 1, 64, 0.28f, 0.125f },
        { 1.0360f, 0.0900f, 1, 66, 0.28f, 0.125f },
        { 1.2222f, 0.1000f, 0, 76, 0.55f, 0.250f },
        { 1.3333f, 0.2833f, 2, 50, 0.90f, 0.500f },
        { 1.3333f, 0.2000f, 0, 74, 0.55f, 0.250f },
        { 1.5556f, 0.1000f, 0, 77, 0.55f, 0.250f },
        { 1.6667f, 0.0900f, 1, 62, 0.28f, 0.125f },
        { 1.6667f, 0.0350f, 3, 96, 0.18f, 0.500f },
        { 1.6667f, 0.2000f, 0, 81, 0.55f, 0.250f },
        { 1.6847f, 0.0900f, 1, 65, 0.28f, 0.125f },
        { 1.7027f, 0.0900f, 1, 71, 0.28f, 0.125f },
        { 1.8889f, 0.1000f, 0, 83, 0.55f, 0.250f },
        { 2.0000f, 0.2833f, 2, 45, 0.90f, 0.500f },
        { 2.0000f, 0.2000f, 0, 81, 0.55f, 0.250f },
        { 2.2222f, 0.1000f, 0, 77, 0.55f, 0.250f },
        { 2.3333f, 0.0900f, 1, 62, 0.28f, 0.125f },
        { 2.3333f, 0.0350f, 3, 96, 0.18f, 0.500f },
        { 2.3333f, 0.2000f, 0, 74, 0.55f, 0.250f },
        { 2.3513f, 0.0900f, 1, 65, 0.28f, 0.125f },
        { 2.3693f, 0.0900f, 1, 71, 0.28f, 0.125f },
        { 2.5556f, 0.1000f, 0, 73, 0.55f, 0.250f },
        { 2.6667f, 0.2833f, 2, 40, 0.90f, 0.500f },
        { 2.6667f, 0.2000f, 0, 71, 0.55f, 0.250f },
        { 2.8889f, 0.1000f, 0, 74, 0.55f, 0.250f },
        { 3.0000f, 0.0900f, 1, 56, 0.28f, 0.125f },
        { 3.0000f, 0.0350f, 3, 96, 0.18f, 0.500f },
        { 3.0000f, 0.2000f, 0, 80, 0.55f, 0.250f },
        { 3.0180f, 0.0900f, 1, 62, 0.28f, 0.125f },
        { 3.0360f, 0.0900f, 1, 64, 0.28f, 0.125f },
        { 3.2222f, 0.1000f, 0, 77, 0.55f, 0.250f },
        { 3.3333f, 0.2833f, 2, 47, 0.90f, 0.500f },
        { 3.3333f, 0.2000f, 0, 76, 0.55f, 0.250f },
        { 3.5556f, 0.1000f, 0, 74, 0.55f, 0.250f },
        { 3.6667f, 0.0900f, 1, 56, 0.28f, 0.125f },
        { 3.6667f, 0.0350f, 3, 96, 0.18f, 0.500f },
        { 3.6667f, 0.2000f, 0, 71, 0.55f, 0.250f },
        { 3.6847f, 0.0900f, 1, 62, 0.28f, 0.125f },
        { 3.7027f, 0.0900f, 1, 64, 0.28f, 0.125f },
        { 3.8889f, 0.1000f, 0, 68, 0.55f, 0.250f },
        { 4.0000f, 1.0000f, 1, 57, 0.20f, 0.250f },
        { 4.0000f, 1.3333f, 2, 45, 0.90f, 0.500f },
        { 4.0000f, 0.2000f, 0, 69, 0.55f, 0.250f },
        { 4.0700f, 0.9300f, 1, 60, 0.20f, 0.250f },
        { 4.1400f, 0.8600f, 1, 64, 0.20f, 0.250f },
        { 4.2100f, 0.7900f, 1, 66, 0.20f, 0.250f },
        { 4.2222f, 0.1000f, 0, 76, 0.55f, 0.250f },
        { 4.2800f, 0.7200f, 1, 69, 0.20f, 0.250f },
        { 4.3333f, 0.0667f, 0, 81, 0.42f, 0.250f },
        { 4.4167f, 0.0667f, 0, 81, 0.50f, 0.250f },
        { 4.5000f, 0.0667f, 0, 81, 0.42f, 0.250f },
        { 4.5833f, 0.0667f, 0, 81, 0.50f, 0.250f },
        { 4.6667f, 0.0667f, 0, 81, 0.42f, 0.250f },
        { 4.7500f, 0.0667f, 0, 81, 0.50f, 0.250f },
        { 4.8333f, 0.0667f, 0, 81, 0.42f, 0.250f },
        { 4.9167f, 0.0667f, 0, 81, 0.50f, 0.250f },
        { 5.0000f, 0.0667f, 0, 81, 0.42f, 0.250f },
        { 5.0833f, 0.0667f, 0, 81, 0.50f, 0.250f },
        { 5.1667f, 0.0667f, 0, 81, 0.42f, 0.250f },
        { 5.2500f, 0.0667f, 0, 81, 0.50f, 0.250f },
    };
    constexpr float jingleLength = 5.733f;

    constexpr ChipNote fanfareNotes[] = {
        { 0.0000f, 0.0900f, 0, 69, 0.55f, 0.250f },
        { 0.0000f, 0.2800f, 2, 45, 0.90f, 0.500f },
        { 0.1000f, 0.0900f, 0, 72, 0.55f, 0.250f },
        { 0.2000f, 0.0900f, 0, 76, 0.55f, 0.250f },
        { 0.3000f, 1.1000f, 1, 64, 0.20f, 0.125f },
        { 0.3000f, 0.2500f, 2, 40, 0.90f, 0.500f },
        { 0.3000f, 0.0500f, 3, 96, 0.25f, 0.500f },
        { 0.3000f, 0.1800f, 0, 81, 0.55f, 0.250f },
        { 0.3400f, 1.1000f, 1, 66, 0.20f, 0.125f },
        { 0.3800f, 1.1000f, 1, 69, 0.20f, 0.125f },
        { 0.4800f, 0.0800f, 0, 79, 0.50f, 0.250f },
        { 0.5600f, 0.9000f, 0, 81, 0.55f, 0.250f },
        { 0.5600f, 1.0000f, 2, 45, 0.90f, 0.500f },
        { 0.5600f, 0.0500f, 3, 96, 0.25f, 0.500f },
    };
    constexpr float fanfareLength = 1.800f;

    inline float midiHz (int m) { return 440.0f * std::pow (2.0f, (float) (m - 69) / 12.0f); }

    template <size_t N>
    constexpr Chip::Score make (const ChipNote (&n)[N], float extra = 0.05f)
    {
        float len = 0.0f;
        for (const auto& x : n) len = std::max (len, x.start + x.dur);
        return { n, (int) N, len + extra };
    }
}

Chip::Score Chip::score (Cue c) noexcept
{
    switch (c)
    {
        case Cue::count:    return make (countNotes);
        case Cue::countOne: return make (countOneNotes);
        case Cue::metro:    return make (metroNotes);
        case Cue::metroOne: return make (metroOneNotes);
        case Cue::armed:    return make (armedNotes);
        case Cue::rec:      return make (recNotes);
        case Cue::closed:   return make (closedNotes);
        case Cue::undo:     return make (undoNotes);
        case Cue::brk:      return make (brkNotes);
        case Cue::fin:      return make (finNotes);
        case Cue::error:    return make (errorNotes);
        case Cue::talk:     return make (talkNotes, 0.0f);
        case Cue::talk2:    return make (talk2Notes, 0.0f);
        case Cue::jump:     return make (jumpNotes);
        case Cue::coin:     return make (coinNotes);
        case Cue::point:    return make (pointNotes);
        case Cue::crash:    return make (crashNotes);
        case Cue::jingle:   return { jingleNotes, (int) std::size (jingleNotes), jingleLength };
        case Cue::fanfare:  return { fanfareNotes, (int) std::size (fanfareNotes), fanfareLength };
        default:            return {};
    }
}

void Chip::prepare (double sampleRate) noexcept
{
    sr = sampleRate > 0 ? sampleRate : 48000.0;
    dt = 1.0 / sr;
    for (auto& p : players) p.active = false;
}

void Chip::trigger (Cue c) noexcept
{
    const auto s = score (c);
    if (s.notes == nullptr || s.count > kMaxNotes)
        return;
    const int slot = (c == Cue::count || c == Cue::countOne || c == Cue::metro || c == Cue::metroOne) ? 0
                   : (c == Cue::jingle || c == Cue::fanfare) ? 2 : 1;
    auto& p = players[(size_t) slot];
    p.s = s;
    p.t = 0.0;
    p.first = 0;
    p.active = true;
    p.phase.fill (0.0);
    p.lfsr.fill (1);
}

float Chip::next() noexcept
{
    float out = 0.0f;
    for (auto& p : players)
    {
        if (! p.active)
            continue;
        const double t = p.t;
        for (int i = p.first; i < p.s.count; ++i)
        {
            const auto& n = p.s.notes[i];
            if (n.start > t)
                break;
            const double age = t - n.start;
            if (age >= n.dur)
            {
                if (i == p.first && age > 1.5) ++p.first;   // давно отзвучавшие в начале списка — пропускаем
                continue;
            }
            const float attack = (float) std::min (1.0, age / 0.002);
            const float release = (float) std::min (1.0, (n.dur - age) / 0.008);
            const float decay = 1.0f - 0.45f * (float) (age / n.dur);
            const float env = n.vol * attack * release * decay;
            const double f = midiHz (n.midi);
            auto& ph = p.phase[(size_t) i];
            float v = 0.0f;
            switch (n.channel)
            {
                case 0:
                case 1: v = ph < n.duty ? 1.0f : -1.0f; break;
                case 2:
                {
                    const float tri = 1.0f - 4.0f * (float) std::abs (ph - 0.5);         // −1…1
                    v = std::floor ((tri + 1.0f) * 7.5f) / 7.5f - 1.0f;                 // 16 ступенек, как у приставки
                    break;
                }
                default:
                {
                    auto& r = p.lfsr[(size_t) i];
                    if (ph + f * 8.0 * dt >= 1.0)
                        r = (uint16_t) ((r >> 1) | (((r ^ (r >> 1)) & 1u) << 14));
                    v = (r & 1u) ? 0.8f : -0.8f;
                    ph += f * 8.0 * dt;
                    ph -= std::floor (ph);
                    out += 0.22f * env * v;
                    continue;
                }
            }
            ph += f * dt;
            if (ph >= 1.0) ph -= 1.0;
            out += 0.22f * env * v;
        }
        p.t += dt;
        if (p.t >= p.s.length)
            p.active = false;
    }
    return out;
}
} // namespace tl
