#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "Settings.h"
#include "audio/Engine.h"
#include "song/Setlist.h"
#include "ui/IntroView.h"
#include "ui/StageView.h"
#include "ui/Theme.h"
#include "ui/TutorialView.h"

namespace tl
{
/**
    Окно приложения: звук через AudioAppComponent, сценарий песни, опрос пробела, интро, обучение и экран конца сета.
    Пробел здесь — единственный вход на сцене: тап — следующая реплика, держать 0,8 с — назад.
    Аудиофайл, брошенный в окно, становится музыкой интро.
*/
class MainComponent final : public juce::AudioAppComponent,
                            public juce::FileDragAndDropTarget,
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

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;

private:
    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;

    void onTap();
    void onBack();
    void selectSong (int index);
    void editSong (double bpmDelta, int barsDelta);
    void hint (const juce::String& text, bool error = true);
    void openAudioSettings();
    void openSetlist();
    void showSetEnd (bool show);
    void startIntro();
    void replayIntro();
    void skipIntro();
    void openTutorial();
    void closeTutorial();
    juce::File appFolder() const { return setlist.file().getParentDirectory(); }
    bool loadIntroMusic();
    void setIntroMusic (const juce::File& source);
    void removeIntroMusic();
    juce::String cueText (const NextStep& s, const Engine::View& v) const;
    static double now();

    static constexpr double kHoldSeconds = 0.8;
    static constexpr double kMaxIntroSeconds = 60.0;

    Settings settings;
    Setlist setlist;
    Engine engine;
    Theme theme;
    StageView stage { theme };
    std::unique_ptr<IntroView> intro;
    std::unique_ptr<SetEndView> setEnd;
    std::unique_ptr<TutorialView> tutorial, tutorialGone;   // ушедшее удаляем на следующем кадре
    double introSeconds = 0.0;                              // своя музыка интро; 0 — джингл
    juce::String introName;
    std::vector<float> scratch;
    std::atomic<bool> hasInput { false };

    int songIndex = 0;
    bool breakDone = false, finaleDone = false, wasRunning = false;
    uint32_t lastExec = 0;
    int lastFilled = 0;
    double finaleEndAt = -1.0, introCreatedAt = 0.0, lastReloadCheck = 0.0;
    juce::String hintText;
    double hintUntil = 0.0;

    bool spaceDown = false, holdFired = false;
    double spaceDownAt = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
} // namespace tl
