#include "Engine.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>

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
    delete clip;
    delete clipIncoming.load();
    delete clipRetired.load();
}

void Engine::setClip (std::unique_ptr<Clip> c)
{
    collectGarbage();
    delete clipIncoming.exchange (c.release(), std::memory_order_acq_rel);   // прежняя так и не дошла до звука
}

void Engine::collectGarbage()
{
    delete clipRetired.exchange (nullptr, std::memory_order_acq_rel);
}

void Engine::prepare (double sr)
{
    // фоновый поток мог взять слой в работу: отменяем и дожидаемся, прежде чем трогать буферы
    for (int l = 0; l < kLayers; ++l)
    {
        auto& j = jobs[(size_t) l];
        j.liveGen.store (++gen[(size_t) l], std::memory_order_release);
        int expected = 1;
        j.state.compare_exchange_strong (expected, 0);
        while (j.state.load() == 2)
            std::this_thread::sleep_for (std::chrono::milliseconds (2));
        j.state.store (0);
    }

    sampleRate = sr > 0 ? sr : 48000.0;
    maxLen = (int64_t) std::ceil (sampleRate * kMaxLoopSeconds);
    seamMax = (int64_t) std::llround (sampleRate * kSeamSeconds);
    for (int l = 0; l < kLayers; ++l)
    {
        raw[(size_t) l].assign ((size_t) maxLen, 0.0f);
        proc[(size_t) l].assign ((size_t) maxLen, 0.0f);
        seam[(size_t) l].assign ((size_t) seamMax, 0.0f);
    }
    chip.prepare (sampleRate);
    running = false;
    pending = Action::none;
    countLeft = breakLeft = finaleLeft = pos = 0;
    layer.fill (LayerState::empty);
    seamOn.fill (false);
    procOn.fill (false);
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
    seamOn[(size_t) l] = procOn[(size_t) l] = false;
    auto& j = jobs[(size_t) l];
    j.liveGen.store (++gen[(size_t) l], std::memory_order_release);   // фоновый поток бросит этот слой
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
        const auto t = (size_t) target;
        layer[t] = LayerState::rec;
        recCount[t] = 0;
        recFrom[t] = pos;
        seamOn[t] = procOn[t] = false;
        auto& j = jobs[t];
        j.liveGen.store (++gen[t], std::memory_order_release);
        if (active.fx[t].kind != fx::Kind::none)
        {
            // обработка начинается вместе с записью: layerFree уже убедился, что фоновый поток слой отпустил
            j.len = loopLen;
            j.start = pos;
            j.seamLen = std::min (seamMax, loopLen / 2);
            j.grid = { sampleRate, spb, active.beatsPerBar };
            j.params = active.fx[t];
            j.gen = gen[t];
            j.recorded.store (0, std::memory_order_relaxed);
            j.done.store (0, std::memory_order_relaxed);
            j.seamReady.store (false, std::memory_order_relaxed);
            j.state.store (1, std::memory_order_release);
        }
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
        if (c == Cue::jingle || c == Cue::fanfare || c == Cue::talk || c == Cue::talk2)
            chip.trigger (c);   // звуки экранов играют всегда
        else cue (c);
    }

    // музыка интро: подменяем, только когда интерфейс забрал прошлую старую
    if (clipRetired.load (std::memory_order_acquire) == nullptr)
        if (Clip* c = clipIncoming.exchange (nullptr, std::memory_order_acq_rel))
        {
            clipRetired.store (clip, std::memory_order_release);
            clip = c;
            clipPos = -1.0;
        }
    if (const uint32_t s = clipPlayReq.load (std::memory_order_acquire); s != seenClipPlay)
    {
        seenClipPlay = s;
        if (clip != nullptr && clip->frames() > 1)
        {
            clipPos = 0.0;
            clipGain = 1.0f;
            clipFade = 0.0f;
        }
    }
    if (const uint32_t s = clipStopReq.load (std::memory_order_acquire); s != seenClipStop)
    {
        seenClipStop = s;
        if (clipPos >= 0.0)
            clipFade = (float) (1.0 / (0.4 * sampleRate));
    }
    const double clipStep = clip != nullptr ? clip->sampleRate / sampleRate : 1.0;
    const int64_t clipFrames = clip != nullptr ? clip->frames() : 0;

    const bool metro = metronomeOn.load (std::memory_order_relaxed);
    const bool monitor = monitorOn.load (std::memory_order_relaxed);
    float blockPeak = 0.0f;

    // докуда фоновый поток обработал первый круг: дальше этого места слой звучит как сыграно
    std::array<int64_t, kLayers> ready {};
    std::array<bool, kLayers> hasFx {};
    for (size_t l = 0; l < (size_t) kLayers; ++l)
    {
        hasFx[l] = running && layer[l] != LayerState::empty && active.fx[l].kind != fx::Kind::none;
        ready[l] = hasFx[l] ? jobs[l].done.load (std::memory_order_acquire) : 0;
    }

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
                        float s = raw[l][(size_t) pos];
                        bool processed = false;
                        if (hasFx[l])
                        {
                            const auto& j = jobs[l];
                            int64_t o = pos - recFrom[l];
                            if (o < 0) o += loopLen;
                            if (o == 0)   // стык готов — с этого круга начало петли берём из seam
                                seamOn[l] = j.seamReady.load (std::memory_order_acquire);
                            if (seamOn[l] && o < j.seamLen) { s = seam[l][(size_t) o]; processed = true; }
                            else if (o < ready[l]) { s = proc[l][(size_t) pos]; processed = true; }
                        }
                        procOn[l] = processed;
                        loops += s;
                    }
                    else if (layer[l] == LayerState::rec)
                    {
                        raw[l][(size_t) pos] = x;
                        if (++recCount[l] >= loopLen)
                        {
                            layer[l] = LayerState::loop;
                            closed = true;
                            cue (Cue::closed);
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

        float cl = 0.0f, cr = 0.0f;
        if (clipPos >= 0.0)
        {
            const auto i0 = (int64_t) clipPos;
            if (i0 + 1 >= clipFrames)
                clipPos = -1.0;
            else
            {
                const float fr = (float) (clipPos - (double) i0);
                const auto a = (size_t) i0;
                cl = (clip->left[a] + (clip->left[a + 1] - clip->left[a]) * fr) * clipGain;
                cr = (clip->right[a] + (clip->right[a + 1] - clip->right[a]) * fr) * clipGain;
                clipPos += clipStep;
                if (clipFade > 0.0f && (clipGain -= clipFade) <= 0.0f)
                    clipPos = -1.0;
            }
        }
        if (outR != nullptr)
        {
            outL[i] = y + cl;
            outR[i] = y + cr;
        }
        else
            outL[i] = y + 0.5f * (cl + cr);
    }

    // фоновому потоку — сколько уже записано: эти сэмплы он может читать
    for (size_t l = 0; l < (size_t) kLayers; ++l)
        if (hasFx[l] && layer[l] != LayerState::empty)
            jobs[l].recorded.store (recCount[l], std::memory_order_release);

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
        if (running && layer[l] == LayerState::loop && active.fx[l].kind != fx::Kind::none)
            fxs = procOn[l] ? 2 : 1;
        aFx[l].store (fxs);
    }
    aPeak.store (peak);
    aClipPlaying.store (clipPos >= 0.0);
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
    v.clipPlaying = aClipPlaying.load();
    return v;
}

// ---------- фоновая обработка ----------

void Engine::stepJob (int l)
{
    auto& j = jobs[(size_t) l];
    const auto L = (size_t) l;
    auto cancelled = [&j] { return j.liveGen.load (std::memory_order_acquire) != j.gen; };
    const int64_t rec = j.recorded.load (std::memory_order_acquire);
    const int64_t available = rec >= j.len ? std::numeric_limits<int64_t>::max() : rec;
    constexpr int64_t kChunk = 8192;   // ~0,2 с звука за раз: между кусками проверяем, не отменили ли запись
    for (;;)
    {
        if (cancelled())
        {
            j.state.store (0, std::memory_order_release);
            return;
        }
        const int64_t before = j.stream.produced();
        const int64_t now = j.stream.pump (raw[L].data(), available, proc[L].data(), seam[L].data(), kChunk);
        j.done.store (std::min (now, j.len), std::memory_order_release);
        if (j.stream.finished())
        {
            fx::blendSeam (seam[L].data(), proc[L].data(), j.len, j.start, j.seamLen, j.seamLen * 2 / 5);
            j.seamReady.store (true, std::memory_order_release);
            j.state.store (3, std::memory_order_release);
            return;
        }
        if (now == before)
            return;   // обработали всё, что успели записать
    }
}

void Engine::pumpJobs()
{
    for (int l = 0; l < kLayers; ++l)
    {
        auto& j = jobs[(size_t) l];
        int expected = 1;
        if (j.state.compare_exchange_strong (expected, 2, std::memory_order_acq_rel))
            j.stream.reset (j.params, j.grid, j.len, j.start, j.seamLen);
        if (j.state.load (std::memory_order_acquire) == 2)   // 2 ставит только этот поток
            stepJob (l);
    }
}

void Engine::workerLoop()
{
    while (! quit.load())
    {
        pumpJobs();
        std::this_thread::sleep_for (std::chrono::milliseconds (5));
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
