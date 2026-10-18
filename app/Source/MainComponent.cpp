#include "MainComponent.h"

#include "audio/Devices.h"

namespace tl
{
double MainComponent::now() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }

MainComponent::MainComponent() : juce::AudioAppComponent (audioDevices)
{
    theme.setDay (settings.flag ("dayTheme", false));
    look.refresh();
    setLookAndFeel (&look);
    engine.setMetronome (settings.flag ("metronome", true));
    engine.setCueSounds (settings.flag ("cueSounds", true));
    monitorWanted = settings.flag ("monitor", false);   // по умолчанию домру слышно напрямую, без двоения
    engine.setMonitor (false);                          // включим, когда станет ясно, что выход не Bluetooth
    songIndex = juce::jlimit (0, juce::jmax (0, setlist.size() - 1), settings.number ("song", 0));
    played.assign ((size_t) setlist.size(), false);
    engine.configure (setlist[songIndex].config());

    addAndMakeVisible (stage);
    stage.setMouseClickGrabsKeyboardFocus (false);
    stage.onAudioSettings = [this] { openAudioSettings(); };
    stage.onToggleTheme = [this] { toggleTheme(); };
    stage.onToggleMetronome = [this] { const bool on = ! engine.view().metronome; engine.setMetronome (on); settings.set ("metronome", on); };
    stage.onToggleCues = [this] { const bool on = ! engine.view().cueSounds; engine.setCueSounds (on); settings.set ("cueSounds", on); };
    stage.onHelp = [this] { openTutorial(); };
    stage.onIntro = [this] { replayIntro(); };
    stage.onEdit = [this] { openEditor(); };
    stage.onTap = [this] { if (! overlay()) onTap(); };
    stage.onBack = [this] { if (! overlay()) onBack(); };
    stage.onDjango = [this]
    {
        if (engine.view().running || overlay()) return;
        closeConfirm();
        stage.startGame (settings.number ("gameBest", 0));
    };
    stage.onGameSound = [this] (Cue c) { engine.playCue (c); };
    stage.onGameBest = [this] (int best) { settings.set ("gameBest", best); };
    stage.onRestartSet = [this] { restartSet (true); };
    stage.onPickSong = [this] (int i) { requestSong (i); };

    tips = std::make_unique<juce::TooltipWindow> (this, 600);
    startIntro();

    setWantsKeyboardFocus (true);
    setSize (1470, 956);

    // звук — после того, как окно показалось: если звуковая карта тянет время, окно уже на экране
    juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainComponent> (this)]
    {
        if (safe != nullptr) safe->openAudio();
    });
    startTimerHz (60);
}

MainComponent::~MainComponent()
{
    stopTimer();
    audioDevices.removeChangeListener (this);
    shutdownAudio();
    setLookAndFeel (nullptr);
}

// ---------- звук ----------

void MainComponent::openAudio()
{
    // счётчик ставится до открытия и сбрасывается с первым звуком: если запуск упал на открытии,
    // следующий берёт выход по умолчанию без входа, а после двух падений не открывает ничего,
    // пока устройства не выберут в окне «Звук»
    const int fails = settings.number ("audioFails", 0);
    settings.set ("audioFails", fails + 1);
    audioTier = juce::jmin (fails, 2);

    juce::AudioDeviceManager::AudioDeviceSetup setup;
    int inputs = 0, outputs = 2;
    if (fails >= 2)
        outputs = 0;
    else
    {
        const auto saved = settings.audioState();
        setup = devices::startupSetup (audioDevices, saved.get(), fails == 0);
        if (fails == 1)
            setup.inputDeviceName = {};
        inputs = setup.inputDeviceName.isEmpty() ? 0 : 1;   // без входа JUCE не подставит микрофон сам
    }
    auto error = audioDevices.initialise (inputs, outputs, nullptr, true, {}, &setup);
    if (error.isNotEmpty() && inputs > 0)
    {
        // вход не открылся вместе с выходом — играем без входа
        setup.inputDeviceName = {};
        inputs = 0;
        error = audioDevices.initialise (0, outputs, nullptr, true, {}, &setup);
    }
    setAudioChannels (inputs, 2);
    audioDevices.addChangeListener (this);
    audioOpened = true;
    applyMonitor();

    // подсказка висит дольше обычного: поверх сцены сейчас интро
    if (error.isNotEmpty())
        hint (txt ("Звуковая карта не открылась: ") + error, false, 15.0);
    else if (fails >= 2)
        hint (txt ("Звук не открылся при прошлых запусках. Выбери устройства: ⌘,"), false, 15.0);
    else if (fails == 1)
        hint (txt ("Звук не открылся в прошлый раз — вход выключен"), false, 15.0);
}

void MainComponent::keepInputSafe()
{
    auto setup = audioDevices.getAudioDeviceSetup();
    if (setup.inputDeviceName.isEmpty() || ! devices::isBluetooth (setup.inputDeviceName))
        return;
    setup.inputDeviceName = {};
    setup.useDefaultInputChannels = false;
    setup.inputChannels.clear();
    audioDevices.setAudioDeviceSetup (setup, true);
    hint (txt ("Микрофон Bluetooth-наушников не подходит — вход выключен"));
}

void MainComponent::applyMonitor()
{
    // через Bluetooth домра вернётся на 0,1–0,2 с позже — это эхо, а не монитор
    const auto out = audioDevices.getAudioDeviceSetup().outputDeviceName;
    engine.setMonitor (monitorWanted && ! devices::isBluetooth (out));
}

void MainComponent::changeListenerCallback (juce::ChangeBroadcaster*)
{
    keepInputSafe();
    applyMonitor();
    if (auto xml = audioDevices.createStateXml())
        settings.setAudioState (xml.get());
}

void MainComponent::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    scratch.assign ((size_t) juce::jmax (samplesPerBlockExpected, 4096), 0.0f);
    auto* device = audioDevices.getCurrentAudioDevice();
    hasInput = device != nullptr && device->getActiveInputChannels().countNumberOfSetBits() > 0;
    // задержка туда и обратно: на неё ядро сдвигает запись, чтобы слои не отставали от того, что слышно
    engine.setLatency (hasInput ? device->getInputLatencyInSamples() + device->getOutputLatencyInSamples() : 0);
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

// ---------- раскладка и служебное ----------

void MainComponent::resized()
{
    const auto b = getLocalBounds();
    stage.setBounds (b);
    for (juce::Component* c : { (juce::Component*) intro.get(), (juce::Component*) tutorial.get(), (juce::Component*) editor.get(),
                                (juce::Component*) audioView.get(), (juce::Component*) setEnd.get() })
        if (c != nullptr) c->setBounds (b);
    if (confirm != nullptr)
    {
        const auto area = stage.area (StageView::Area::layers);
        const int w = juce::jmin (640, area.getWidth() - 32);
        confirm->setBounds (juce::Rectangle<int> (w, 184).withCentre (area.getCentre()));
    }
}

template <typename T>
void MainComponent::retire (std::unique_ptr<T>& c)
{
    if (c == nullptr)
        return;
    c->setVisible (false);
    gone.push_back (std::move (c));   // мы можем быть внутри его же кнопки — удалим на следующем кадре
}

void MainComponent::hint (const juce::String& text, bool error, double seconds)
{
    hintText = text;
    hintUntil = now() + seconds;
    if (error)
    {
        engine.playCue (Cue::error);
        stage.djangoError();
    }
}

bool MainComponent::blockedWhileRunning (const juce::String& what)
{
    if (! engine.view().running)
        return false;
    hint (what + txt (" — только на стопе"));
    return true;
}

void MainComponent::toggleTheme()
{
    theme.setDay (! theme.isDay());
    look.refresh();
    settings.set ("dayTheme", theme.isDay());
    repaint();
}

// ---------- песни и сет ----------

void MainComponent::selectSong (int index)
{
    if (setlist.size() == 0) return;
    songIndex = (index % setlist.size() + setlist.size()) % setlist.size();
    settings.set ("song", songIndex);
    engine.configure (setlist[songIndex].config());
    breakDone = finaleDone = false;
}

void MainComponent::requestSong (int index)
{
    if (setlist.size() == 0) return;
    index = (index % setlist.size() + setlist.size()) % setlist.size();
    if (! engine.view().running)
    {
        selectSong (index);
        return;
    }
    if (index == songIndex)
    {
        restartSong();
        return;
    }
    // во время игры — только с подтверждением: мышью или Enter
    ask (txt ("Перейти к «") + setlist[index].title + txt ("»? Петля остановится."), txt ("Перейти"), [this, index]
    {
        engine.stop();
        selectSong (index);
    });
}

void MainComponent::restartSong()
{
    auto reset = [this]
    {
        engine.stop();
        breakDone = finaleDone = false;
    };
    if (engine.view().running)
        ask (txt ("Начать «") + setlist[songIndex].title + txt ("» сначала? Петля остановится."), txt ("Сначала"), reset);
    else
        reset();
}

void MainComponent::restartSet (bool askFirst)
{
    auto reset = [this]
    {
        engine.stop();
        played.assign ((size_t) setlist.size(), false);
        showSetEnd (false);
        selectSong (0);
    };
    bool anyPlayed = false;
    for (bool b : played) anyPlayed = anyPlayed || b;
    if (askFirst && (engine.view().running || anyPlayed))
        ask (engine.view().running ? txt ("Начать сет с первой песни? Петля остановится, отметки «сыграно» сотрутся.")
                                   : txt ("Начать сет с первой песни? Отметки «сыграно» сотрутся."),
             txt ("Сначала"), reset);
    else
        reset();
}

void MainComponent::ask (const juce::String& question, const juce::String& okLabel, std::function<void()> ok)
{
    closeConfirm();
    confirm = std::make_unique<ConfirmView> (theme, question, okLabel, std::move (ok));
    confirm->onClose = [this] { closeConfirm(); };
    addAndMakeVisible (*confirm);
    resized();
    if (tips) tips->toFront (false);
}

void MainComponent::closeConfirm() { retire (confirm); }

// ---------- сценарий песни ----------

void MainComponent::onTap()
{
    const auto v = engine.view();
    const auto s = nextStep (v, breakDone, finaleDone);
    switch (s.step)
    {
        case Step::start:
            stage.stopGame();
            engine.configure (setlist[songIndex].config());
            breakDone = finaleDone = false;
            engine.start();
            break;
        case Step::countIn:  break;
        case Step::record:   engine.arm (Action::record, s.layer); break;
        case Step::breakBar: engine.arm (Action::breakBar); break;
        case Step::finale:   engine.arm (Action::finale); break;
        case Step::nextSong: selectSong (songIndex + 1); break;
    }
}

void MainComponent::onBack()
{
    const auto v = engine.view();
    if (! v.running)
    {
        if (finaleDone) { finaleDone = false; hint (txt ("Песня сначала"), false); }
        return;
    }
    engine.back();
}

juce::String MainComponent::cueText (const NextStep& s, const Engine::View& v) const
{
    const auto& song = setlist[songIndex];
    auto layerName = [&song] (int i) { return accusative (song.layers[juce::jlimit (0, song.layers.size() - 1, i)].name); };
    switch (s.step)
    {
        case Step::start:    return txt ("Старт: отсчёт и запись ") + layerName (0);
        case Step::countIn:  return v.countIn ? txt ("Отсчёт, дальше запись ") + layerName (0) : txt ("Финал — петля гаснет");
        case Step::record:   return txt ("Записать ") + layerName (s.layer) + (s.afterClose ? txt (" после этого круга") : juce::String());
        case Step::breakBar: return s.afterClose ? txt ("Брейк после этого круга") : txt ("Брейк на такт");
        case Step::finale:   return s.afterClose ? txt ("Финал после этого круга") : txt ("Финал в конце квадрата");
        case Step::nextSong:
            return songIndex + 1 >= setlist.size() ? txt ("Сет пройден. Дальше — с первой песни")
                                                   : txt ("Следующая песня: ") + setlist[songIndex + 1].title;
    }
    return {};
}

// ---------- экраны ----------

void MainComponent::startIntro()
{
    if (intro != nullptr)
        return;
    stage.stopGame();
    // Джанго выходит, играет под джингл и перелетает на своё место
    intro = std::make_unique<IntroView> (theme, [this] { return stage.djangoHome(); });
    intro->onFinished = [this]
    {
        stage.setDjangoHidden (false);
        retire (intro);
        if (! settings.flag ("tutorialDone", false))
            openTutorial();   // первый запуск: Джанго рассказывает, как играть
    };
    addAndMakeVisible (*intro);
    intro->setBounds (getLocalBounds());
    stage.setDjangoHidden (true);
    introCreatedAt = now();
}

void MainComponent::replayIntro()
{
    if (blockedWhileRunning (txt ("Интро")))
        return;
    if (! overlay())
    {
        closeConfirm();
        startIntro();
    }
}

void MainComponent::openTutorial()
{
    if (blockedWhileRunning (txt ("Обучение")))
        return;
    if (tutorial != nullptr || intro != nullptr || editor != nullptr || audioView != nullptr)
        return;
    closeConfirm();
    stage.stopGame();
    showSetEnd (false);
    tutorial = std::make_unique<TutorialView> (theme, [this] (TutorialView::Target t)
    {
        switch (t)
        {
            case TutorialView::Target::header:  return stage.area (StageView::Area::header);
            case TutorialView::Target::now:     return stage.area (StageView::Area::now);
            case TutorialView::Target::layers:  return stage.area (StageView::Area::layers);
            case TutorialView::Target::setlist: return stage.area (StageView::Area::setlist);
            case TutorialView::Target::key:     return stage.area (StageView::Area::key);
            case TutorialView::Target::none:    break;
        }
        return juce::Rectangle<int>();
    });
    tutorial->onSound = [this] (TutorialView::Sound s)
    {
        switch (s)
        {
            case TutorialView::Sound::blipLow:  engine.playCue (Cue::talk); break;
            case TutorialView::Sound::blipHigh: engine.playCue (Cue::talk2); break;
            case TutorialView::Sound::tapOk:    engine.playCue (Cue::armed); break;
            case TutorialView::Sound::holdOk:   engine.playCue (Cue::undo); break;
            case TutorialView::Sound::wrong:    engine.playCue (Cue::error); break;
        }
    };
    tutorial->onFinished = [this] { closeTutorial(); };
    addAndMakeVisible (*tutorial);
    tutorial->setBounds (getLocalBounds());
    if (tips) tips->toFront (false);
}

void MainComponent::closeTutorial()
{
    if (tutorial == nullptr)
        return;
    settings.set ("tutorialDone", true);
    retire (tutorial);
}

void MainComponent::openEditor()
{
    if (blockedWhileRunning (txt ("Редактор")))
        return;
    if (overlay() && setEnd == nullptr)
        return;
    closeConfirm();
    stage.stopGame();
    showSetEnd (false);
    look.refresh();
    editor = std::make_unique<EditorView> (theme, setlist, songIndex);
    editor->onClose = [this] (int sel) { closeEditor (sel); };
    editor->onChanged = [this] (int index, bool structural)
    {
        if (structural)
            played.assign ((size_t) setlist.size(), false);   // порядок поменялся — отметки сета уже не о том
        else if (index == songIndex)
            engine.configure (setlist[songIndex].config());
    };
    addAndMakeVisible (*editor);
    editor->setBounds (getLocalBounds());
    if (tips) tips->toFront (false);
}

void MainComponent::closeEditor (int selected)
{
    if (editor == nullptr)
        return;
    retire (editor);
    played.resize ((size_t) setlist.size(), false);
    selectSong (selected);
    grabKeyboardFocus();
}

void MainComponent::openAudioSettings()
{
    if (blockedWhileRunning (txt ("Звук")))
        return;
    if (overlay() || ! audioOpened)
        return;
    closeConfirm();
    stage.stopGame();
    audioView = std::make_unique<AudioView> (theme, audioDevices, monitorWanted);
    audioView->onMonitor = [this] (bool on)
    {
        monitorWanted = on;
        settings.set ("monitor", on);
        applyMonitor();
    };
    audioView->onClose = [this] { closeAudioSettings(); };
    audioView->onProblem = [this] (const juce::String& e) { hint (txt ("Звуковая карта не открылась: ") + e); };
    addAndMakeVisible (*audioView);
    audioView->setBounds (getLocalBounds());
    if (tips) tips->toFront (false);
}

void MainComponent::closeAudioSettings()
{
    retire (audioView);
    grabKeyboardFocus();
}

void MainComponent::showSetEnd (bool show)
{
    if (show && setEnd == nullptr)
    {
        stage.stopGame();
        setEnd = std::make_unique<SetEndView> (theme);
        setEnd->onClick = [this] { restartSet (false); };
        addAndMakeVisible (*setEnd);
        setEnd->setBounds (getLocalBounds());
        engine.playCue (Cue::fanfare);
    }
    else if (! show)
        retire (setEnd);
}

// ---------- клавиши ----------

bool MainComponent::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey)
        return true;   // пробел обрабатывает таймер: тап или удержание
    const int code = key.getKeyCode();
    const bool esc = key == juce::KeyPress::escapeKey;

    if (intro != nullptr) { intro->skip(); return true; }
    if (tutorial != nullptr) { if (esc) closeTutorial(); return true; }
    if (editor != nullptr) { if (esc) closeEditor (editor->selected()); return true; }   // поля сами забрали свои клавиши
    if (audioView != nullptr) { if (esc) closeAudioSettings(); return true; }
    if (confirm != nullptr)
    {
        if (code == juce::KeyPress::returnKey) { confirm->accept(); return true; }
        if (esc) { confirm->cancel(); return true; }
    }
    if (setEnd != nullptr)
    {
        if (esc) showSetEnd (false);
        return true;
    }
    if (stage.gameOn())
    {
        if (esc) { stage.stopGame(); return true; }
        if (code == juce::KeyPress::upKey) { stage.gamePress(); return true; }
        if (code == juce::KeyPress::downKey) return true;   // присед — по удержанию, его опрашивает таймер
    }

    // буквы — в обеих раскладках
    const auto ch = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());
    auto is = [ch] (juce::juce_wchar lat, juce::juce_wchar cyr) { return ch == lat || ch == cyr || ch == cyr - 0x20; };
    if (is ('m', 0x44c)) { stage.onToggleMetronome(); return true; }                     // m или ь
    if (is ('s', 0x44b)) { stage.onToggleCues(); return true; }                          // s или ы
    if (is ('t', 0x435)) { toggleTheme(); return true; }                                 // t или е
    if (is ('p', 0x437)) { openEditor(); return true; }                                  // p или з
    if (is ('h', 0x440)) { openTutorial(); return true; }                                // h или р
    if (is ('i', 0x448)) { replayIntro(); return true; }                                 // i или ш
    if (key.getModifiers().isCommandDown() && (code == ',' || ch == 0x431))              // ⌘, или ⌘б
    {
        openAudioSettings();
        return true;
    }
    return false;
}

// ---------- кадр ----------

void MainComponent::timerCallback()
{
    const double t = now();
    gone.clear();

    // фокус у окна — значит, клавиши наши
    if (auto* peer = getPeer())
        if (peer->isFocused() && ! hasKeyboardFocus (true))
            grabKeyboardFocus();

    auto v = engine.view();
    if (v.ready && ! audioConfirmed)
    {
        audioConfirmed = true;
        settings.set ("audioFails", 0);   // звук пошёл — запуск удался
        if (audioTier == 1)
        {
            // без входа заработало — так и запомним, вход потом включают в окне «Звук»
            juce::XmlElement xml ("DEVICESETUP");
            xml.setAttribute ("audioOutputDeviceName", audioDevices.getAudioDeviceSetup().outputDeviceName);
            xml.setAttribute ("audioInputDeviceName", juce::String());
            settings.setAudioState (&xml);
        }
    }

    if (intro != nullptr && ! intro->begun() && (v.ready || t - introCreatedAt > 1.5))
    {
        intro->begin (t);
        engine.playCue (Cue::jingle);
    }

    if (t - lastReloadCheck > 1.0)
    {
        lastReloadCheck = t;
        if (setlist.reloadIfChanged())
        {
            songIndex = juce::jlimit (0, juce::jmax (0, setlist.size() - 1), songIndex);
            played.assign ((size_t) setlist.size(), false);
            if (! v.running) engine.configure (setlist[songIndex].config());
            if (editor != nullptr) editor->refresh();
            hint (setlist.lastError().isNotEmpty() ? setlist.lastError() : txt ("Сет-лист обновлён"), setlist.lastError().isNotEmpty());
        }
    }

    // пробел: отпустил быстрее 0,8 с — тап; держишь 0,8 с — назад, один раз. В редакторе пробел печатает текст.
    const bool focused = hasKeyboardFocus (true);
    const bool down = editor == nullptr && audioView == nullptr && focused
                      && juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::spaceKey);
    const bool game = stage.gameOn() && ! overlay();
    if (down && ! spaceDown)
    {
        spaceDown = true;
        holdFired = false;
        spaceDownAt = t;
        if (game) stage.gamePress();   // в игре прыжок — сразу по нажатию
    }
    if (down && spaceDown && ! holdFired && t - spaceDownAt >= kHoldSeconds)
    {
        holdFired = true;
        if (game) {}
        else if (tutorial != nullptr) tutorial->hold();
        else if (intro == nullptr && setEnd == nullptr) onBack();
    }
    if (! down && spaceDown)
    {
        spaceDown = false;
        if (! holdFired)
        {
            if (game) {}
            else if (intro != nullptr) intro->skip();
            else if (tutorial != nullptr) tutorial->tap();
            else if (setEnd != nullptr) restartSet (false);
            else onTap();
        }
    }
    const bool duck = game && focused && juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::downKey);
    if (duck != duckDown)
    {
        duckDown = duck;
        stage.gameDuck (duck);
    }

    // что сработало в ядре
    if (v.running && ! wasRunning) { breakDone = finaleDone = false; lastFilled = 0; }
    if (v.executedSeq != lastExec)
    {
        lastExec = v.executedSeq;
        if (v.executed == Action::breakBar) breakDone = true;
        if (v.executed == Action::finale) { finaleDone = true; finaleEndAt = -1.0; }
    }
    int filled = 0;
    for (int i = 0; i < v.songLayers; ++i) filled += v.layers[(size_t) i] != LayerState::empty ? 1 : 0;
    if (v.running && filled < lastFilled) breakDone = false;   // сняли слой — брейк снова впереди
    lastFilled = filled;
    if (wasRunning && ! v.running && finaleDone)
    {
        if ((size_t) songIndex < played.size()) played[(size_t) songIndex] = true;   // песня сыграна до финала
        if (songIndex + 1 >= setlist.size())
            finaleEndAt = t + 0.8;                                                   // последняя — экран конца сета
    }
    if (finaleEndAt > 0.0 && t >= finaleEndAt)
    {
        finaleEndAt = -1.0;
        showSetEnd (true);
    }
    wasRunning = v.running;

    if (covered())
        return;   // сцену целиком закрыл другой экран — не рисуем её зря

    const double hold = spaceDown && ! holdFired && ! game ? juce::jlimit (0.0, 1.0, (t - spaceDownAt) / kHoldSeconds) : 0.0;
    StageView::Frame f;
    f.v = v;
    f.hold = hold;
    f.now = t;
    f.setlist = &setlist;
    f.played = &played;
    f.songIndex = songIndex;
    f.cue = cueText (nextStep (v, breakDone, finaleDone), v);
    f.hint = t < hintUntil ? hintText : juce::String();
    stage.setFrame (f);
}
} // namespace tl
