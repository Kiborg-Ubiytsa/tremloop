#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "Settings.h"
#include "audio/Engine.h"
#include "song/Setlist.h"
#include "ui/AudioView.h"
#include "ui/EditorView.h"
#include "ui/IntroView.h"
#include "ui/StageView.h"
#include "ui/Theme.h"
#include "ui/TutorialView.h"
#include "ui/Widgets.h"

namespace tl
{
/** Свой менеджер звука — базовый класс раньше AudioAppComponent, чтобы жить дольше него. */
struct AudioDevicesHolder
{
    juce::AudioDeviceManager audioDevices;
};

/**
    Окно приложения: звук, сценарий песни, опрос пробела, экраны поверх сцены (интро, обучение, редактор,
    звук, конец сета) и окно «точно?».

    Пробел — главный вход на сцене: тап — следующая реплика, держать 0,8 с — назад. То, что во время игры
    сбивает сет (смена песни, сброс), спрашивает «точно?»: ответ — мышью или Enter, пробелом — нельзя.

    Звук открывается после показа окна и никогда не берёт вход у Bluetooth-наушников (см. audio/Devices.h).
*/
class MainComponent final : private AudioDevicesHolder,
                            public juce::AudioAppComponent,
                            private juce::Timer,
                            private juce::ChangeListener
{
public:
    MainComponent();
    ~MainComponent() override;

    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& info) override;
    void releaseResources() override {}

    void resized() override;
    bool keyPressed (const juce::KeyPress& key) override;

private:
    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;

    void openAudio();
    void keepInputSafe();
    void applyMonitor();

    // сценарий песни
    void onTap();
    void onBack();
    juce::String cueText (const NextStep& s, const Engine::View& v) const;

    // песни и сет
    void selectSong (int index);
    void requestSong (int index);
    void restartSong();
    void restartSet (bool ask);
    void ask (const juce::String& question, const juce::String& okLabel, std::function<void()> ok);
    void closeConfirm();

    // экраны поверх сцены
    void startIntro();
    void replayIntro();
    void openTutorial();
    void closeTutorial();
    void openEditor();
    void closeEditor (int selected);
    void openAudioSettings();
    void closeAudioSettings();
    void showSetEnd (bool show);
    bool covered() const { return intro != nullptr || editor != nullptr || audioView != nullptr || setEnd != nullptr; }
    bool overlay() const { return covered() || tutorial != nullptr; }
    template <typename T> void retire (std::unique_ptr<T>& c);

    void toggleTheme();
    void hint (const juce::String& text, bool error = true, double seconds = 2.5);
    bool blockedWhileRunning (const juce::String& what);
    static double now();

    static constexpr double kHoldSeconds = 0.8;

    Settings settings;
    Setlist setlist;
    Engine engine;
    Theme theme;
    PixelLook look { theme };
    StageView stage { theme };
    std::unique_ptr<IntroView> intro;
    std::unique_ptr<SetEndView> setEnd;
    std::unique_ptr<TutorialView> tutorial;
    std::unique_ptr<EditorView> editor;
    std::unique_ptr<AudioView> audioView;
    std::unique_ptr<ConfirmView> confirm;
    std::vector<std::unique_ptr<juce::Component>> gone;   // ушедшие экраны: удаляем на следующем кадре
    std::unique_ptr<juce::TooltipWindow> tips;
    std::vector<float> scratch;
    std::atomic<bool> hasInput { false };
    bool audioOpened = false, audioConfirmed = false;
    int audioTier = 0;
    bool monitorWanted = false;                           // слышать домру через программу (окно «Звук»)                                    // 0 — как обычно, 1 — без входа, 2 — без звука

    int songIndex = 0;
    std::vector<bool> played;                             // какие песни сета уже сыграны до финала
    bool breakDone = false, finaleDone = false, wasRunning = false;
    uint32_t lastExec = 0;
    int lastFilled = 0;
    double finaleEndAt = -1.0, introCreatedAt = 0.0, lastReloadCheck = 0.0;
    juce::String hintText;
    double hintUntil = 0.0;

    bool spaceDown = false, holdFired = false, duckDown = false;
    double spaceDownAt = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
} // namespace tl
