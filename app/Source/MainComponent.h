#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "audio/Engine.h"
#include "ui/StageView.h"
#include "ui/Theme.h"

namespace tl
{
/** Окно приложения: звук через AudioAppComponent, экран сцены и опрос пробела. */
class MainComponent final : public juce::AudioAppComponent, private juce::Timer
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
    void openAudioSettings();

    static constexpr double kHoldSeconds = 0.8;

    Engine engine;
    Theme theme;
    StageView stage { theme };
    std::vector<float> scratch;
    std::atomic<bool> hasInput { false };

    bool spaceDown = false, holdFired = false, focusTaken = false;
    double spaceDownAt = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
} // namespace tl
