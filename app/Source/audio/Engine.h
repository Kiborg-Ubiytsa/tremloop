#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

namespace tl
{
/** Состояние слоя петли. */
enum class LayerState : int
{
    empty = 0,
    rec = 1,
    loop = 2
};

/**
    Звуковое ядро TREMOLOOP. Чистый C++ без JUCE, чтобы его можно было тестировать отдельно.

    Модель: у песни один квадрат длиной bars × beatsPerBar долей. Все слои — ровно один квадрат,
    выровнены по общей позиции pos. Пробел ставит реплику «на взвод», и она срабатывает
    на ближайшей сильной доле, а если идёт запись — в момент, когда слой замкнётся.

    Потоки: process() — только звуковой поток. tap(), back(), set*() и view() — любой поток,
    общение через атомики, без блокировок и выделения памяти в звуковом потоке.
*/
class Engine
{
public:
    static constexpr int kLayers = 4;
    static constexpr double kMaxLoopSeconds = 60.0;

    /** Вызывать вне звукового потока: выделяет буферы слоёв. */
    void prepare (double sampleRate);

    /** Звуковой поток. in может быть nullptr (входа нет). */
    void process (const float* in, float* outL, float* outR, int numSamples) noexcept;

    // --- команды из интерфейса ---
    void tap() noexcept { tapRequests.fetch_add (1, std::memory_order_release); }
    void back() noexcept { backRequests.fetch_add (1, std::memory_order_release); }
    void setTempo (double bpm) noexcept;          // применяется, когда транспорт стоит
    void setBars (int bars) noexcept;             // 1…16, применяется, когда транспорт стоит
    void setMetronome (bool on) noexcept { metronomeOn.store (on); }
    void setMonitor (bool on) noexcept { monitorOn.store (on); }

    /** Снимок для интерфейса. */
    struct View
    {
        bool running = false;
        bool countIn = false;
        bool armed = false;
        bool breakOn = false;
        bool metronome = true;
        double bpm = 180.0;
        int bars = 8;
        int beatsPerBar = 4;
        double beatPos = 0.0;          // позиция в долях внутри квадрата (во время отсчёта — внутри такта отсчёта)
        std::array<LayerState, kLayers> layers {};
        std::array<double, kLayers> recFromBeat {};   // откуда пишется слой, в долях
        float inputPeak = 0.0f;
    };
    View view() const noexcept;

    /** Что сделает следующий тап — для подписи на клавише-пробеле. */
    enum class NextCue { start, record, breakBar };
    static NextCue nextCue (const View& v) noexcept;
    static int firstEmpty (const View& v) noexcept;

private:
    void start() noexcept;
    void fire() noexcept;
    void handleBack() noexcept;
    void triggerClick (bool accent) noexcept;
    float nextClick() noexcept;
    int recordingLayer() const noexcept;
    void publish() noexcept;

    // --- состояние звукового потока ---
    double sampleRate = 48000.0;
    bool running = false;
    bool armed = false;
    int64_t spb = 16000;          // сэмплов в доле
    int64_t barLen = 64000;
    int64_t loopLen = 512000;
    int64_t maxLen = 0;
    int64_t pos = 0;
    int64_t countLeft = 0;
    int64_t breakLeft = 0;
    int beatsPerBar = 4;
    int bars = 8;
    double bpm = 180.0;
    std::array<LayerState, kLayers> layer {};
    std::array<int64_t, kLayers> recCount {};
    std::array<int64_t, kLayers> recFrom {};
    std::array<std::vector<float>, kLayers> buffers;
    int seenTaps = 0, seenBacks = 0;
    float peak = 0.0f;

    // щелчок метронома: пульсовая волна, как у приставки
    double clickPhase = 0.0, clickFreq = 1046.5;
    int64_t clickLeft = 0, clickLen = 1;

    // --- общие с интерфейсом ---
    std::atomic<int> tapRequests { 0 }, backRequests { 0 };
    std::atomic<double> wantBpm { 180.0 };
    std::atomic<int> wantBars { 8 };
    std::atomic<bool> metronomeOn { true }, monitorOn { true };

    std::atomic<bool> aRunning { false }, aCountIn { false }, aArmed { false }, aBreak { false };
    std::atomic<double> aBeatPos { 0.0 }, aBpm { 180.0 };
    std::atomic<int> aBars { 8 };
    std::array<std::atomic<int>, kLayers> aLayer {};
    std::array<std::atomic<double>, kLayers> aRecFrom {};
    std::atomic<float> aPeak { 0.0f };
};
} // namespace tl
