#include "Engine.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace tl
{
Engine::Engine (bool backgroundWorker) : useWorker (backgroundWorker)
{
    if (useWorker)
        worker = std::thread ([this] { workerLoop(); });
}

Engine::~Engine()
{
    quit.store (true);
    if (worker.joinable())
        worker.join();
}

void Engine::prepare (double sr)
{
    // фоновый поток мог взять слой в работу: дожидаемся, прежде чем трогать буферы
    for (auto& j : jobs)
    {
        int expected = 1;
        j.state.compare_exchange_strong (expected, 0);
        while (j.state.load() == 2)
            std::this_thread::sleep_for (std::chrono::milliseconds (2));
        j.state.store (0);
    }

    sampleRate = sr > 0 ? sr : 48000.0;
    maxLen = (int64_t) std::ceil (sampleRate * kMaxLoopSeconds);
    for (int l = 0; l < kLayers; ++l)
    {
        raw[(size_t) l].assign ((size_t) maxLen, 0.0f);
        proc[(size_t) l].assign ((size_t) maxLen, 0.0f);
    }
    chip.prepare (sampleRate);
    running = false;
    pending = Action::none;
    countLeft = breakLeft = finaleLeft = pos = 0;
    layer.fill (LayerState::empty);
    useProc.fill (false);
    recCount.fill (0);
    recFrom.fill (0);
    publish();
}

void Engine::configure (const SongConfig& c)
{
    const int next = 1 - cfgIndex.load();
    cfg[(size_t) next] = c;
    cfgIndex.store (next, std::memory_order_release);
    aBpm.store (c.bpm);
    aBars.store (c.bars);
    aBeats.store (c.beatsPerBar);
    aSongLayers.store (std::clamp (c.layers, 1, kLayers));
}

void Engine::arm (Action a, int l) noexcept
{
    armType.store ((int) a);
    armLayer.store (l);
    armReq.fetch_add (1, std::memory_order_release);
}

void Engine::playCue (Cue c) noexcept
{
    cueType.store ((int) c);
    cueReq.fetch_add (1, std::memory_order_release);
}

void Engine::cue (Cue c) noexcept
{
    if (cueSoundsOn.load (std::memory_order_relaxed))
        chip.trigger (c);
}

int Engine::recordingLayer() const noexcept
{
    for (int i = 0; i < kLayers; ++i)
        if (layer[(size_t) i] == LayerState::rec)
            return i;
    return -1;
}

bool Engine::layerFree (int l) noexcept
{
    if (layer[(size_t) l] != LayerState::empty)
        return false;
    auto& j = jobs[(size_t) l];
    int s = j.state.load (std::memory_order_acquire);
    if (s == 1 && j.state.compare_exchange_strong (s, 0)) return true;
    if (s == 3) { j.state.store (0); return true; }
    return s == 0;   // 2 — фоновый поток ещё читает буфер, слой пока занят
}

void Engine::clearLayer (int l) noexcept
{
    layer[(size_t) l] = LayerState::empty;
    useProc[(size_t) l] = false;
    ++gen[(size_t) l];
    auto& j = jobs[(size_t) l];
    int s = j.state.load (std::memory_order_acquire);
    if (s == 1) j.state.compare_exchange_strong (s, 0);
    else if (s == 3) j.state.store (0);
}

void Engine::startTransport() noexcept
{
    active = cfg[(size_t) cfgIndex.load (std::memory_order_acquire)];
    active.layers = std::clamp (active.layers, 1, kLayers);
    active.beatsPerBar = std::clamp (active.beatsPerBar, 2, 7);
    active.bpm = std::clamp (active.bpm, 40.0, 320.0);
    spb = std::max<int64_t> (1, (int64_t) std::llround (sampleRate * 60.0 / active.bpm));
    barLen = spb * active.beatsPerBar;
    active.bars = std::clamp (active.bars, 1, 32);
    while (active.bars > 1 && barLen * active.bars > maxLen)
        --active.bars;            // квадрат не длиннее буфера
    loopLen = barLen * active.bars;
    for (int l = 0; l < kLayers; ++l)
        clearLayer (l);
    pos = 0;
    countLeft = barLen;           // такт отсчёта
    breakLeft = finaleLeft = 0;
    running = true;
    pending = Action::record;     // после отсчёта сразу пишем первый слой
    pendingLayer = 0;
}

void Engine::execute (Action a, int l) noexcept
{
    if (a == Action::record)
    {
        int target = -1;
        if (l >= 0 && l < active.layers && layerFree (l))
            target = l;
        for (int i = 0; target < 0 && i < active.layers; ++i)
            if (layerFree (i)) target = i;
        if (target < 0)
        {
            cue (Cue::error);
            return;
        }
        layer[(size_t) target] = LayerState::rec;
        recCount[(size_t) target] = 0;
        recFrom[(size_t) target] = pos;
        useProc[(size_t) target] = false;
        ++gen[(size_t) target];
        cue (Cue::rec);
    }
    else if (a == Action::breakBar)
    {
        breakLeft = barLen;
        cue (Cue::brk);
    }
    else if (a == Action::finale)
    {
        finaleLen = finaleLeft = spb * 2;   // «раз» следующего квадрата и затухание на две доли
        cue (Cue::fin);
    }
    else
        return;
    ++execSeq;
    execType = a;
}

void Engine::handleBack() noexcept
{
    if (const int r = recordingLayer(); r >= 0)
    {
        clearLayer (r);                 // отменить запись
        cue (Cue::undo);
        return;
    }
    if (pending != Action::none && running && countLeft == 0)
    {
        pending = Action::none;         // снять реплику со взвода
        cue (Cue::undo);
        return;
    }
    for (int l = kLayers - 1; l >= 0; --l)
    {
        if (layer[(size_t) l] == LayerState::loop)
        {
            clearLayer (l);             // снять последний слой
            cue (Cue::undo);
            return;
        }
    }
    running = false;                    // нечего снимать — стоп
    pending = Action::none;
    countLeft = breakLeft = finaleLeft = 0;
}

void Engine::process (const float* in, float* outL, float* outR, int n) noexcept
{
    if (const uint32_t s = stopReq.load (std::memory_order_acquire); s != seenStop)
    {
        seenStop = s;
        running = false;
        pending = Action::none;
        countLeft = breakLeft = finaleLeft = 0;
        for (int l = 0; l < kLayers; ++l) clearLayer (l);
    }
    if (const uint32_t s = startReq.load (std::memory_order_acquire); s != seenStart)
    {
        seenStart = s;
        if (! running)
            startTransport();
    }
    if (const uint32_t s = armReq.load (std::memory_order_acquire); s != seenArm)
    {
        seenArm = s;
        if (running && finaleLeft == 0)
        {
            pending = (Action) armType.load();
            pendingLayer = armLayer.load();
            cue (Cue::armed);
        }
    }
    for (const uint32_t s = backReq.load (std::memory_order_acquire); seenBack != s; ++seenBack)
        handleBack();
    if (const uint32_t s = cueReq.load (std::memory_order_acquire); s != seenCue)
    {
        seenCue = s;
        const auto c = (Cue) cueType.load();
        if (c == Cue::jingle || c == Cue::fanfare) chip.trigger (c);   // звуки экранов играют всегда
        else cue (c);
    }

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
                    chip.trigger (cpos == 0 ? Cue::countOne : Cue::count);
                --countLeft;
            }
            else
            {
                const bool barEdge = pos % barLen == 0;
                if (pos % spb == 0 && metro && finaleLeft == 0)
                    chip.trigger (barEdge ? Cue::metroOne : Cue::metro);
                if (pending != Action::none && finaleLeft == 0 && recordingLayer() < 0)
                {
                    const bool due = pending == Action::finale ? pos == 0 : barEdge;
                    if (due)
                    {
                        const auto a = pending;
                        pending = Action::none;
                        execute (a, pendingLayer);
                    }
                }

                bool closed = false;
                float loops = 0.0f;
                for (size_t l = 0; l < (size_t) kLayers; ++l)
                {
                    if (layer[l] == LayerState::loop)
                    {
                        auto& j = jobs[l];
                        if (! useProc[l] && pos == recFrom[l] && j.state.load (std::memory_order_acquire) == 3)
                        {
                            useProc[l] = j.gen == gen[l];   // обработка готова — со своего круга слой звучит обработанным
                            j.state.store (0);
                        }
                        loops += useProc[l] ? proc[l][(size_t) pos] : raw[l][(size_t) pos];
                    }
                    else if (layer[l] == LayerState::rec)
                    {
                        raw[l][(size_t) pos] = x;
                        if (++recCount[l] >= loopLen)
                        {
                            layer[l] = LayerState::loop;
                            closed = true;
                            cue (Cue::closed);
                            if (active.fx[l].kind != fx::Kind::none)
                            {
                                auto& j = jobs[l];
                                j.len = loopLen;
                                j.grid = { sampleRate, spb, active.beatsPerBar };
                                j.params = active.fx[l];
                                j.gen = gen[l];
                                j.state.store (1, std::memory_order_release);
                            }
                        }
                    }
                }

                if (breakLeft > 0)
                    --breakLeft;
                else if (finaleLeft > 0)
                {
                    y += loops * (float) finaleLeft / (float) finaleLen;
                    if (--finaleLeft == 0)
                    {
                        running = false;            // песня кончилась
                        pending = Action::none;
                        for (int l = 0; l < kLayers; ++l) clearLayer (l);
                    }
                }
                else
                    y += loops;

                if (++pos >= loopLen)
                    pos = 0;
                // слой замкнулся, а запись следующего уже на взводе — стартуем с этого же сэмпла
                if (closed && pending == Action::record)
                {
                    pending = Action::none;
                    execute (Action::record, pendingLayer);
                }
            }
        }

        y += chip.next();
        outL[i] = y;
        if (outR != nullptr)
            outR[i] = y;
    }

    peak = std::max (blockPeak, peak * 0.85f);
    everProcessed = true;
    publish();
}

void Engine::publish() noexcept
{
    aReady.store (everProcessed);
    aRunning.store (running);
    aCountIn.store (running && countLeft > 0);
    aBreak.store (breakLeft > 0);
    aFinale.store (finaleLeft > 0);
    if (running)
    {
        aBpm.store (active.bpm);
        aBars.store (active.bars);
        aBeats.store (active.beatsPerBar);
        aSongLayers.store (active.layers);
    }
    const double beat = countLeft > 0 ? (double) (barLen - countLeft) / (double) spb : (double) pos / (double) spb;
    aBeatPos.store (running ? beat : 0.0);
    aPending.store ((int) pending);
    aPendingLayer.store (pending == Action::record ? pendingLayer : -1);
    aExecuted.store ((int) execType);
    aExecSeq.store (execSeq);
    for (size_t l = 0; l < (size_t) kLayers; ++l)
    {
        aLayer[l].store ((int) layer[l]);
        aRecFrom[l].store ((double) recFrom[l] / (double) spb);
        int fxs = 0;
        if (layer[l] == LayerState::loop && active.fx[l].kind != fx::Kind::none)
            fxs = useProc[l] ? 2 : 1;
        aFx[l].store (fxs);
    }
    aPeak.store (peak);
}

Engine::View Engine::view() const noexcept
{
    View v;
    v.ready = aReady.load();
    v.running = aRunning.load();
    v.countIn = aCountIn.load();
    v.breakOn = aBreak.load();
    v.finaleOn = aFinale.load();
    v.metronome = metronomeOn.load();
    v.cueSounds = cueSoundsOn.load();
    v.bpm = aBpm.load();
    v.bars = aBars.load();
    v.beatsPerBar = aBeats.load();
    v.songLayers = aSongLayers.load();
    v.beatPos = aBeatPos.load();
    for (size_t l = 0; l < (size_t) kLayers; ++l)
    {
        v.layers[l] = (LayerState) aLayer[l].load();
        v.recFromBeat[l] = aRecFrom[l].load();
        v.fxState[l] = aFx[l].load();
    }
    v.pending = (Action) aPending.load();
    v.pendingLayer = aPendingLayer.load();
    v.executed = (Action) aExecuted.load();
    v.executedSeq = aExecSeq.load();
    v.inputPeak = aPeak.load();
    return v;
}

// ---------- фоновая обработка ----------

void Engine::runJob (int l)
{
    auto& j = jobs[(size_t) l];
    fx::process (j.params, j.grid, raw[(size_t) l].data(), proc[(size_t) l].data(), j.len);
    j.state.store (3, std::memory_order_release);
}

void Engine::pumpJobs()
{
    for (int l = 0; l < kLayers; ++l)
    {
        int expected = 1;
        if (jobs[(size_t) l].state.compare_exchange_strong (expected, 2))
            runJob (l);
    }
}

void Engine::workerLoop()
{
    while (! quit.load())
    {
        pumpJobs();
        std::this_thread::sleep_for (std::chrono::milliseconds (15));
    }
}

// ---------- сценарий песни ----------

NextStep nextStep (const Engine::View& v, bool breakDone, bool finaleDone) noexcept
{
    if (! v.running)
        return { finaleDone ? Step::nextSong : Step::start, -1, false };
    if (v.countIn || v.finaleOn || finaleDone)
        return { Step::countIn, -1, false };
    int rec = -1, empty = -1;
    for (int l = 0; l < std::min (v.songLayers, Engine::kLayers); ++l)
    {
        if (v.layers[(size_t) l] == LayerState::rec) rec = l;
        if (v.layers[(size_t) l] == LayerState::empty && empty < 0) empty = l;
    }
    if (empty >= 0 && ! breakDone)
        return { Step::record, empty, rec >= 0 };
    if (! breakDone)
        return { Step::breakBar, -1, rec >= 0 };
    return { Step::finale, -1, rec >= 0 };
}
} // namespace tl
