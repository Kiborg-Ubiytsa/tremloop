#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

#include "audio/Chip.h"
#include "audio/LayerFx.h"

namespace tl
{
/** Состояние слоя петли. */
enum class LayerState : int
{
    empty = 0,
    rec = 1,
    loop = 2
};

/** Реплика, которую пробел ставит «на взвод». */
enum class Action : int
{
    none = 0,
    record = 1,     // встаёт на сильную долю (или на замыкание текущей записи)
    breakBar = 2,   // брейк: петля молчит такт; встаёт на сильную долю
    finale = 3      // финал: в конце квадрата петля звучит ещё доль 2 и гаснет, песня кончилась
};

/** Своя музыка интро: аудиофайл, прочитанный целиком. Частота — файла, ядро пересчитывает на ходу. */
struct Clip
{
    std::vector<float> left, right;
    double sampleRate = 48000.0;
    int64_t frames() const noexcept { return (int64_t) std::min (left.size(), right.size()); }
};

/** Песня так, как её видит ядро. Меняется только на стопе. */
struct SongConfig
{
    double bpm = 180.0;
    int bars = 8;
    int beatsPerBar = 4;
    int layers = 4;                          // сколько слоёв в песне, 1…4
    std::array<fx::Params, 4> fx {};
};

/**
    Звуковое ядро TREMOLOOP. Чистый C++ без JUCE, чтобы его можно было тестировать отдельно.

    Квадрат длиной bars × beatsPerBar долей; все слои — ровно один квадрат, выровнены по общей позиции.
    Обработка слоя (бас, помпа) идёт в фоновом потоке прямо во время записи, кусками по мере поступления звука:
    к замыканию слой уже обработан и с первого же круга звучит обработанным. Ждать нечего.

    Потоки: process() — только звуковой поток. Остальное — поток интерфейса; общение через атомики,
    без блокировок и выделения памяти в звуковом потоке.
*/
class Engine
{
public:
    static constexpr int kLayers = 4;
    static constexpr double kMaxLoopSeconds = 45.0;
    static constexpr double kSeamSeconds = 0.25;    // стык петли: начало, обработанное ещё раз с прогретым концом

    explicit Engine (bool backgroundWorker = true);
    ~Engine();

    /** Вне звукового потока: выделяет буферы. */
    void prepare (double sampleRate);

    /** Звуковой поток. in может быть nullptr (входа нет). */
    void process (const float* in, float* outL, float* outR, int numSamples) noexcept;

    // --- команды интерфейса ---
    void configure (const SongConfig& c);           // только на стопе
    void start() noexcept { startReq.fetch_add (1, std::memory_order_release); }
    void arm (Action a, int layer = 0) noexcept;
    void back() noexcept { backReq.fetch_add (1, std::memory_order_release); }
    void stop() noexcept { stopReq.fetch_add (1, std::memory_order_release); }
    void playCue (Cue c) noexcept;
    void setMetronome (bool on) noexcept { metronomeOn.store (on); }
    void setCueSounds (bool on) noexcept { cueSoundsOn.store (on); }
    void setMonitor (bool on) noexcept { monitorOn.store (on); }

    /** Музыка интро. Пустой Clip — своей музыки нет. Старую освобождает collectGarbage() в потоке интерфейса. */
    void setClip (std::unique_ptr<Clip> c);
    void playClip() noexcept { clipPlayReq.fetch_add (1, std::memory_order_release); }
    void stopClip() noexcept { clipStopReq.fetch_add (1, std::memory_order_release); }   // гаснет за 0,4 с
    void collectGarbage();

    /** Для проверок без фонового потока: обработать слои синхронно. */
    void pumpJobs();

    /** Снимок для интерфейса. */
    struct View
    {
        bool ready = false;           // звук уже идёт
        bool running = false;
        bool countIn = false;
        bool breakOn = false;
        bool finaleOn = false;
        bool metronome = true;
        bool cueSounds = true;
        double bpm = 180.0;
        int bars = 8;
        int beatsPerBar = 4;
        int songLayers = 4;
        double beatPos = 0.0;          // доли внутри квадрата (во время отсчёта — внутри такта отсчёта)
        std::array<LayerState, kLayers> layers {};
        std::array<double, kLayers> recFromBeat {};
        std::array<int, kLayers> fxState {};   // 0 — без обработки, 1 — обработка не успела, звучит как сыграно, 2 — звучит обработанным
        Action pending = Action::none;
        int pendingLayer = -1;
        uint32_t executedSeq = 0;
        Action executed = Action::none;
        float inputPeak = 0.0f;
        bool clipPlaying = false;
    };
    View view() const noexcept;

private:
    /** Обработка слоя. Заказывает звуковой поток в начале записи, делает фоновый — по мере записи. */
    struct Job
    {
        std::atomic<int> state { 0 };           // 0 нет, 1 заказана, 2 в работе, 3 готова
        std::atomic<uint32_t> liveGen { 0 };    // поколение слоя сейчас: разошлось с gen — запись отменили
        std::atomic<int64_t> recorded { 0 };    // сколько записано (пишет звуковой поток)
        std::atomic<int64_t> done { 0 };        // сколько первого круга обработано (пишет фоновый)
        std::atomic<bool> seamReady { false };  // стык готов: со второго круга начало берём из seam
        int64_t len = 0, start = 0, seamLen = 0;
        fx::Grid grid;
        fx::Params params;
        uint32_t gen = 0;
        fx::Stream stream;                      // только фоновый поток
    };

    void startTransport() noexcept;
    void execute (Action a, int layer) noexcept;
    void handleBack() noexcept;
    void clearLayer (int l) noexcept;
    bool layerFree (int l) noexcept;
    int recordingLayer() const noexcept;
    void cue (Cue c) noexcept;
    void publish() noexcept;
    void workerLoop();
    void stepJob (int l);

    // --- звуковой поток ---
    double sampleRate = 48000.0;
    SongConfig active;
    bool running = false;
    int64_t spb = 16000, barLen = 64000, loopLen = 512000, maxLen = 0, seamMax = 0;
    int64_t pos = 0, countLeft = 0, breakLeft = 0, finaleLeft = 0, finaleLen = 1;
    Action pending = Action::none;
    int pendingLayer = 0;
    std::array<LayerState, kLayers> layer {};
    std::array<int64_t, kLayers> recCount {}, recFrom {};
    std::array<uint32_t, kLayers> gen {};
    std::array<bool, kLayers> seamOn {}, procOn {};
    std::array<std::vector<float>, kLayers> raw, proc, seam;
    std::array<Job, kLayers> jobs;
    uint32_t seenStart = 0, seenArm = 0, seenBack = 0, seenStop = 0, seenCue = 0;
    uint32_t execSeq = 0;
    Action execType = Action::none;
    float peak = 0.0f;
    bool everProcessed = false;
    Chip chip;
    Clip* clip = nullptr;            // звуковой поток владеет, пока музыка его
    double clipPos = -1.0;           // < 0 — не играет
    float clipGain = 1.0f, clipFade = 0.0f;
    uint32_t seenClipPlay = 0, seenClipStop = 0;

    // --- общие с интерфейсом ---
    std::array<SongConfig, 2> cfg {};
    std::atomic<int> cfgIndex { 0 };
    std::atomic<uint32_t> startReq { 0 }, armReq { 0 }, backReq { 0 }, stopReq { 0 }, cueReq { 0 };
    std::atomic<int> armType { 0 }, armLayer { 0 }, cueType { 0 };
    std::atomic<bool> metronomeOn { true }, cueSoundsOn { true }, monitorOn { true };

    std::atomic<bool> aReady { false }, aRunning { false }, aCountIn { false }, aBreak { false }, aFinale { false };
    std::atomic<double> aBeatPos { 0.0 }, aBpm { 180.0 };
    std::atomic<int> aBars { 8 }, aBeats { 4 }, aSongLayers { 4 }, aPending { 0 }, aPendingLayer { -1 }, aExecuted { 0 };
    std::atomic<uint32_t> aExecSeq { 0 };
    std::array<std::atomic<int>, kLayers> aLayer {}, aFx {};
    std::array<std::atomic<double>, kLayers> aRecFrom {};
    std::atomic<float> aPeak { 0.0f };
    std::atomic<bool> aClipPlaying { false };

    // музыка интро: новую кладёт интерфейс, старую звуковой поток отдаёт обратно — освобождать ему нельзя
    std::atomic<Clip*> clipIncoming { nullptr }, clipRetired { nullptr };
    std::atomic<uint32_t> clipPlayReq { 0 }, clipStopReq { 0 };

    // --- фоновая обработка ---
    bool useWorker;
    std::atomic<bool> quit { false };
    std::thread worker;
};

/** Что сделает следующий тап пробела. Логика сценария песни — в одном месте и с проверками. */
enum class Step { start, countIn, record, breakBar, finale, nextSong };
struct NextStep
{
    Step step = Step::start;
    int layer = -1;           // для record
    bool afterClose = false;  // record/break во время записи: сработает, когда слой замкнётся
};
NextStep nextStep (const Engine::View& v, bool breakDone, bool finaleDone) noexcept;
} // namespace tl
