#include "MainComponent.h"

namespace tl
{
MainComponent::MainComponent()
{
    addAndMakeVisible (stage);
    stage.onAudioSettings = [this] { openAudioSettings(); };
    stage.onToggleTheme = [this] { theme.toggle(); };
    stage.onToggleMetronome = [this] { engine.setMetronome (! engine.view().metronome); };

    setWantsKeyboardFocus (true);
    stage.setWantsKeyboardFocus (false);
    stage.setMouseClickGrabsKeyboardFocus (false);
    setSize (1470, 956);

    setAudioChannels (1, 2);   // вход домры и стерео-выход; macOS спросит доступ к микрофону
    startTimerHz (60);
}

MainComponent::~MainComponent()
{
    stopTimer();
    shutdownAudio();
}

void MainComponent::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    scratch.assign ((size_t) juce::jmax (samplesPerBlockExpected, 4096), 0.0f);
    auto* device = deviceManager.getCurrentAudioDevice();
    hasInput = device != nullptr && device->getActiveInputChannels().countNumberOfSetBits() > 0;
    engine.prepare (sampleRate);
}

void MainComponent::getNextAudioBlock (const juce::AudioSourceChannelInfo& info)
{
    auto* buffer = info.buffer;
    const int channels = buffer->getNumChannels();
    if (channels == 0 || info.numSamples <= 0)
        return;

    const bool input = hasInput.load();
    int done = 0;
    while (done < info.numSamples)
    {
        const int n = juce::jmin (info.numSamples - done, (int) scratch.size());
        const int start = info.startSample + done;
        const float* in = nullptr;
        if (input)
        {
            // вход лежит в нулевом канале, а мы его перезапишем выходом — сначала копия
            juce::FloatVectorOperations::copy (scratch.data(), buffer->getReadPointer (0, start), n);
            in = scratch.data();
        }
        float* left = buffer->getWritePointer (0, start);
        float* right = channels > 1 ? buffer->getWritePointer (1, start) : nullptr;
        engine.process (in, left, right, n);
        done += n;
    }
    for (int c = 2; c < channels; ++c)
        buffer->clear (c, info.startSample, info.numSamples);
}

void MainComponent::resized()
{
    stage.setBounds (getLocalBounds());
}

bool MainComponent::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey)
        return true;   // пробел обрабатывает таймер: тап или удержание

    const auto v = engine.view();
    const int code = key.getKeyCode();
    if (code == juce::KeyPress::upKey && ! v.running) { engine.setTempo (v.bpm + 5.0); return true; }
    if (code == juce::KeyPress::downKey && ! v.running) { engine.setTempo (v.bpm - 5.0); return true; }
    if (code == juce::KeyPress::rightKey && ! v.running) { engine.setBars (v.bars + 1); return true; }
    if (code == juce::KeyPress::leftKey && ! v.running) { engine.setBars (v.bars - 1); return true; }

    const auto ch = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());
    if (ch == 'm' || ch == (juce::juce_wchar) 0x44c) { engine.setMetronome (! v.metronome); return true; }   // m или ь
    if (ch == 't' || ch == (juce::juce_wchar) 0x435) { theme.toggle(); return true; }                      // t или е
    if (key == juce::KeyPress (',', juce::ModifierKeys::commandModifier, 0)) { openAudioSettings(); return true; }
    return false;
}

void MainComponent::timerCallback()
{
    if (! focusTaken && isShowing())
    {
        grabKeyboardFocus();
        focusTaken = hasKeyboardFocus (true);
    }

    // пробел: отпустил быстрее 0,8 с — тап; держишь 0,8 с — шаг назад, один раз
    const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const bool down = hasKeyboardFocus (true) && juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::spaceKey);
    if (down && ! spaceDown)
    {
        spaceDown = true;
        holdFired = false;
        spaceDownAt = t;
    }
    if (down && spaceDown && ! holdFired && t - spaceDownAt >= kHoldSeconds)
    {
        holdFired = true;
        engine.back();
    }
    if (! down && spaceDown)
    {
        spaceDown = false;
        if (! holdFired)
            engine.tap();
    }
    const double hold = spaceDown && ! holdFired ? juce::jlimit (0.0, 1.0, (t - spaceDownAt) / kHoldSeconds) : 0.0;
    stage.setFrame (engine.view(), hold, t);
}

void MainComponent::openAudioSettings()
{
    auto* selector = new juce::AudioDeviceSelectorComponent (deviceManager, 1, 2, 1, 2, false, false, true, false);
    selector->setSize (560, 420);
    juce::DialogWindow::LaunchOptions o;
    o.content.setOwned (selector);
    o.dialogTitle = txt ("Звук: интерфейс, вход и буфер");
    o.dialogBackgroundColour = theme.palette().panel;
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = true;
    o.resizable = false;
    o.launchAsync();
    focusTaken = false;   // вернём фокус окну, когда диалог закроют
}
} // namespace tl
