#include "Engine.h"

#include <algorithm>
#include <cmath>

namespace tl
{
void Engine::prepare (double sr)
{
    sampleRate = sr > 0 ? sr : 48000.0;
    maxLen = (int64_t) std::ceil (sampleRate * kMaxLoopSeconds);
    for (auto& b : buffers)
        b.assign ((size_t) maxLen, 0.0f);
    running = false;
    armed = false;
    countLeft = breakLeft = pos = 0;
    layer.fill (LayerState::empty);
    recCount.fill (0);
    recFrom.fill (0);
    clickLen = std::max<int64_t> (1, (int64_t) (sampleRate * 0.035));
    publish();
}

void Engine::setTempo (double newBpm) noexcept
{
    wantBpm.store (std::clamp (newBpm, 40.0, 320.0));
}

void Engine::setBars (int newBars) noexcept
{
    wantBars.store (std::clamp (newBars, 1, 16));
}

int Engine::recordingLayer() const noexcept
{
    for (int i = 0; i < kLayers; ++i)
        if (layer[(size_t) i] == LayerState::rec)
            return i;
    return -1;
}

void Engine::start() noexcept
{
    bpm = wantBpm.load();
    bars = wantBars.load();
    spb = std::max<int64_t> (1, (int64_t) std::llround (sampleRate * 60.0 / bpm));
    barLen = spb * beatsPerBar;
    // квадрат не длиннее буфера: лишние такты отрезаются
    while (bars > 1 && barLen * bars > maxLen)
        --bars;
    loopLen = barLen * bars;
    pos = 0;
    countLeft = barLen;      // такт отсчёта
    breakLeft = 0;
    running = true;
    armed = true;            // после отсчёта сразу пишем первый слой
}

void Engine::fire() noexcept
{
    armed = false;
    for (int i = 0; i < kLayers; ++i)
    {
        if (layer[(size_t) i] == LayerState::empty)
        {
            layer[(size_t) i] = LayerState::rec;
            recCount[(size_t) i] = 0;
            recFrom[(size_t) i] = pos;
            return;
        }
    }
    breakLeft = barLen;      // все слои заняты: брейк на такт
}

void Engine::handleBack() noexcept
{
    if (const int r = recordingLayer(); r >= 0)
    {
        layer[(size_t) r] = LayerState::empty;   // отменить запись
        return;
    }
    if (armed && running && countLeft == 0)
    {
        armed = false;
        return;
    }
    for (int i = kLayers - 1; i >= 0; --i)
    {
        if (layer[(size_t) i] == LayerState::loop)
        {
            layer[(size_t) i] = LayerState::empty;   // снять последний слой
            return;
        }
    }
    running = false;                              // нечего снимать — стоп
    armed = false;
    countLeft = breakLeft = 0;
}

void Engine::triggerClick (bool accent) noexcept
{
    clickFreq = accent ? 1046.5 : 523.25;          // «раз» на октаву выше
    clickPhase = 0.0;
    clickLeft = clickLen;
}

float Engine::nextClick() noexcept
{
    if (clickLeft <= 0)
        return 0.0f;
    const float env = (float) clickLeft / (float) clickLen;
    const float sq = clickPhase < 0.25 ? 1.0f : -1.0f;      // пульс 25 %
    clickPhase += clickFreq / sampleRate;
    if (clickPhase >= 1.0)
        clickPhase -= 1.0;
    --clickLeft;
    return 0.18f * env * sq;
}

void Engine::process (const float* in, float* outL, float* outR, int n) noexcept
{
    // команды из интерфейса
    const int taps = tapRequests.load (std::memory_order_acquire);
    for (; seenTaps != taps; ++seenTaps)
    {
        if (! running)
            start();
        else if (! armed)
            armed = true;
    }
    const int backs = backRequests.load (std::memory_order_acquire);
    for (; seenBacks != backs; ++seenBacks)
        handleBack();

    const bool metro = metronomeOn.load (std::memory_order_relaxed);
    const bool monitor = monitorOn.load (std::memory_order_relaxed);
    float blockPeak = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        const float x = in != nullptr ? in[i] : 0.0f;
        blockPeak = std::max (blockPeak, std::abs (x));
        float y = monitor ? x : 0.0f;

        if (running)
        {
            if (countLeft > 0)
            {
                const int64_t cpos = barLen - countLeft;
                if (cpos % spb == 0)
                    triggerClick (cpos == 0);
                --countLeft;
            }
            else
            {
                const bool barEdge = pos % barLen == 0;
                if (pos % spb == 0 && metro)
                    triggerClick (barEdge);
                if (barEdge && armed && recordingLayer() < 0)
                    fire();

                bool closed = false;
                float loops = 0.0f;
                for (size_t l = 0; l < (size_t) kLayers; ++l)
                {
                    auto& buf = buffers[l];
                    if (layer[l] == LayerState::loop)
                        loops += buf[(size_t) pos];
                    else if (layer[l] == LayerState::rec)
                    {
                        buf[(size_t) pos] = x;
                        if (++recCount[l] >= loopLen)
                        {
                            layer[l] = LayerState::loop;
                            closed = true;
                        }
                    }
                }
                if (breakLeft > 0)
                    --breakLeft;
                else
                    y += loops;

                if (++pos >= loopLen)
                    pos = 0;
                // слой замкнулся, а пробел уже был нажат — следующий слой с этого же сэмпла
                if (closed && armed)
                    fire();
            }
        }

        y += nextClick();
        outL[i] = y;
        if (outR != nullptr)
            outR[i] = y;
    }

    peak = std::max (blockPeak, peak * 0.85f);
    publish();
}

void Engine::publish() noexcept
{
    aRunning.store (running);
    aCountIn.store (running && countLeft > 0);
    aArmed.store (armed);
    aBreak.store (breakLeft > 0);
    aBpm.store (running ? bpm : wantBpm.load());
    aBars.store (running ? bars : wantBars.load());
    const double beat = countLeft > 0 ? (double) (barLen - countLeft) / (double) spb
                                      : (double) pos / (double) spb;
    aBeatPos.store (running ? beat : 0.0);
    for (size_t l = 0; l < (size_t) kLayers; ++l)
    {
        aLayer[l].store ((int) layer[l]);
        aRecFrom[l].store ((double) recFrom[l] / (double) spb);
    }
    aPeak.store (peak);
}

Engine::View Engine::view() const noexcept
{
    View v;
    v.running = aRunning.load();
    v.countIn = aCountIn.load();
    v.armed = aArmed.load();
    v.breakOn = aBreak.load();
    v.metronome = metronomeOn.load();
    v.bpm = aBpm.load();
    v.bars = aBars.load();
    v.beatsPerBar = beatsPerBar;
    v.beatPos = aBeatPos.load();
    for (size_t l = 0; l < (size_t) kLayers; ++l)
    {
        v.layers[l] = (LayerState) aLayer[l].load();
        v.recFromBeat[l] = aRecFrom[l].load();
    }
    v.inputPeak = aPeak.load();
    return v;
}

int Engine::firstEmpty (const View& v) noexcept
{
    for (int i = 0; i < kLayers; ++i)
        if (v.layers[(size_t) i] == LayerState::empty)
            return i;
    return -1;
}

Engine::NextCue Engine::nextCue (const View& v) noexcept
{
    if (! v.running)
        return NextCue::start;
    return firstEmpty (v) >= 0 ? NextCue::record : NextCue::breakBar;
}
} // namespace tl
