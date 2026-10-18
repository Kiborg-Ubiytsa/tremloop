#include "MainComponent.h"

namespace tl
{
double MainComponent::now() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }

MainComponent::MainComponent()
{
    theme.setDay (settings.flag ("dayTheme", false));
    engine.setMetronome (settings.flag ("metronome", true));
    engine.setCueSounds (settings.flag ("cueSounds", true));
    songIndex = juce::jlimit (0, juce::jmax (0, setlist.size() - 1), settings.number ("song", 0));
    engine.configure (setlist[songIndex].config());

    addAndMakeVisible (stage);
    stage.onAudioSettings = [this] { openAudioSettings(); };
    stage.onToggleTheme = [this] { theme.setDay (! theme.isDay()); settings.set ("dayTheme", theme.isDay()); };
    stage.onToggleMetronome = [this] { const bool on = ! engine.view().metronome; engine.setMetronome (on); settings.set ("metronome", on); };
    stage.onToggleCues = [this] { const bool on = ! engine.view().cueSounds; engine.setCueSounds (on); settings.set ("cueSounds", on); };
    stage.onOpenSetlist = [this] { openSetlist(); };
    stage.setMouseClickGrabsKeyboardFocus (false);

    loadIntroMusic();
    startIntro();

    setWantsKeyboardFocus (true);
    setSize (1470, 956);

    const auto saved = settings.audioState();
    setAudioChannels (1, 2, saved.get());   // вход домры и стерео-выход; macOS спросит доступ к микрофону
    deviceManager.addChangeListener (this);

    startTimerHz (60);
}

MainComponent::~MainComponent()
{
    stopTimer();
    deviceManager.removeChangeListener (this);
    shutdownAudio();
}

void MainComponent::changeListenerCallback (juce::ChangeBroadcaster*)
{
    if (auto xml = deviceManager.createStateXml())
        settings.setAudioState (xml.get());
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
    if (intro) intro->setBounds (getLocalBounds());
    if (tutorial) tutorial->setBounds (getLocalBounds());
    if (setEnd) setEnd->setBounds (getLocalBounds());
}

// ---------- интро ----------

void MainComponent::startIntro()
{
    if (intro != nullptr)
        return;
    // Джанго выходит, играет под джингл или свою музыку и перелетает на своё место
    intro = std::make_unique<IntroView> (theme, [this] { return stage.djangoHome(); });
    if (introSeconds > 0.0)
        intro->setMusic (introSeconds, txt ("Музыка интро — ") + introName + txt (" · ⌫ вернуть джингл"));
    else
        intro->setMusic (IntroView::kJingleJumpAt, txt ("Своя музыка для интро — перетащи аудиофайл в окно"));
    intro->onClick = [this] { skipIntro(); };
    intro->onFinished = [this]
    {
        stage.setDjangoHidden (false);
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainComponent> (this)]
        {
            if (safe == nullptr) return;
            safe->intro.reset();
            if (! safe->settings.flag ("tutorialDone", false))
                safe->openTutorial();   // первый запуск: Джанго рассказывает, как играть
        });
    };
    addAndMakeVisible (*intro);
    intro->setBounds (getLocalBounds());
    stage.setDjangoHidden (true);
    introCreatedAt = now();
}

void MainComponent::replayIntro()
{
    if (engine.view().running)
    {
        hint (txt ("Интро — на стопе: держи пробел, чтобы остановиться"));
        return;
    }
    if (intro == nullptr && tutorial == nullptr && setEnd == nullptr)
        startIntro();
}

void MainComponent::skipIntro()
{
    if (intro == nullptr)
        return;
    intro->skip();
    if (introSeconds > 0.0)
        engine.stopClip();   // своя музыка гаснет, пока Джанго прыгает
}

namespace
{
    bool isAudioFile (const juce::File& f)
    {
        return f.existsAsFile() && f.hasFileExtension ("wav;wave;aif;aiff;aifc;flac;mp3;m4a;aac;caf;ogg");
    }
}

bool MainComponent::loadIntroMusic()
{
    introSeconds = 0.0;
    introName = {};
    const auto found = appFolder().findChildFiles (juce::File::findFiles, false, "intro.*");
    juce::File file;
    for (const auto& f : found)
        if (isAudioFile (f)) { file = f; break; }

    std::unique_ptr<juce::AudioFormatReader> reader;
    if (file.existsAsFile())
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        reader.reset (formats.createReaderFor (file));
    }
    if (reader == nullptr || reader->lengthInSamples < 2 || reader->sampleRate <= 0.0)
    {
        engine.setClip (std::make_unique<Clip>());
        return false;
    }

    const auto total = reader->lengthInSamples;
    const int n = (int) juce::jmin<juce::int64> (total, (juce::int64) (reader->sampleRate * kMaxIntroSeconds));
    juce::AudioBuffer<float> buf (2, n);
    buf.clear();
    reader->read (&buf, 0, n, 0, true, true);   // моно попадёт в оба канала

    // громкость как у джингла, края без щелчков; длинную запись обрезаем с затуханием
    const float peak = buf.getMagnitude (0, n);
    if (peak > 0.0f) buf.applyGain (0.5f / peak);
    const int in = juce::jmin (n / 2, (int) (reader->sampleRate * 0.005));
    buf.applyGainRamp (0, in, 0.0f, 1.0f);
    const int out = juce::jmin (n / 2, (int) (reader->sampleRate * (total > n ? 1.0 : 0.02)));
    buf.applyGainRamp (n - out, out, 1.0f, 0.0f);

    auto clip = std::make_unique<Clip>();
    clip->sampleRate = reader->sampleRate;
    clip->left.assign (buf.getReadPointer (0), buf.getReadPointer (0) + n);
    clip->right.assign (buf.getReadPointer (1), buf.getReadPointer (1) + n);
    engine.setClip (std::move (clip));
    introSeconds = (double) n / reader->sampleRate;
    introName = settings.text ("introName");
    if (introName.isEmpty()) introName = file.getFileName();
    return true;
}

void MainComponent::setIntroMusic (const juce::File& source)
{
    const auto folder = appFolder();
    folder.createDirectory();
    for (const auto& old : folder.findChildFiles (juce::File::findFiles, false, "intro.*"))
        old.deleteFile();
    const auto dest = folder.getChildFile ("intro" + source.getFileExtension().toLowerCase());
    if (! source.copyFileTo (dest))
    {
        hint (txt ("Не получилось скопировать файл в папку приложения"));
        return;
    }
    settings.set ("introName", source.getFileName());
    if (! loadIntroMusic())
    {
        hint (txt ("Не получилось прочитать файл — подойдёт wav, aiff, flac, mp3 или m4a"));
        return;
    }
    hint (txt ("Интро теперь под твою запись. I — посмотреть"), false);
    replayIntro();
}

void MainComponent::removeIntroMusic()
{
    for (const auto& old : appFolder().findChildFiles (juce::File::findFiles, false, "intro.*"))
        old.deleteFile();
    settings.set ("introName", juce::String());
    engine.stopClip();
    loadIntroMusic();
    hint (txt ("Интро снова под джингл"), false);
}

bool MainComponent::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (isAudioFile (juce::File (f))) return true;
    return false;
}

void MainComponent::filesDropped (const juce::StringArray& files, int, int)
{
    for (const auto& f : files)
        if (isAudioFile (juce::File (f)))
        {
            setIntroMusic (juce::File (f));
            return;
        }
}

// ---------- обучение ----------

void MainComponent::openTutorial()
{
    if (engine.view().running)
    {
        hint (txt ("Обучение — на стопе: держи пробел, чтобы остановиться"));
        return;
    }
    if (tutorial != nullptr || intro != nullptr)
        return;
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
}

void MainComponent::closeTutorial()
{
    if (tutorial == nullptr)
        return;
    settings.set ("tutorialDone", true);
    tutorial->setVisible (false);
    tutorialGone = std::move (tutorial);   // мы можем быть внутри его же метода — удалим на следующем кадре
}

void MainComponent::hint (const juce::String& text, bool error)
{
    hintText = text;
    hintUntil = now() + 2.5;
    if (error) engine.playCue (Cue::error);
}

void MainComponent::selectSong (int index)
{
    if (engine.view().running)
    {
        hint (txt ("Песню меняем на стопе — держи пробел, чтобы остановиться"));
        return;
    }
    if (setlist.size() == 0) return;
    songIndex = (index % setlist.size() + setlist.size()) % setlist.size();
    settings.set ("song", songIndex);
    engine.configure (setlist[songIndex].config());
    breakDone = finaleDone = false;
}

void MainComponent::editSong (double bpmDelta, int barsDelta)
{
    if (engine.view().running)
    {
        hint (bpmDelta != 0.0 ? txt ("Темп меняем на стопе — держи пробел, чтобы остановиться")
                              : txt ("Такты меняем на стопе — держи пробел, чтобы остановиться"));
        return;
    }
    auto& s = setlist.edit (songIndex);
    s.bpm = juce::jlimit (40.0, 320.0, s.bpm + bpmDelta);
    s.bars = juce::jlimit (1, 32, s.bars + barsDelta);
    setlist.save();
    engine.configure (s.config());
    hint (s.meta(), false);
}

void MainComponent::onTap()
{
    const auto v = engine.view();
    const auto s = nextStep (v, breakDone, finaleDone);
    switch (s.step)
    {
        case Step::start:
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

void MainComponent::showSetEnd (bool show)
{
    if (show && setEnd == nullptr)
    {
        setEnd = std::make_unique<SetEndView> (theme);
        addAndMakeVisible (*setEnd);
        setEnd->setBounds (getLocalBounds());
        engine.playCue (Cue::fanfare);
    }
    else if (! show && setEnd != nullptr)
        setEnd.reset();
}

bool MainComponent::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey)
        return true;   // пробел обрабатывает таймер: тап или удержание
    const int code = key.getKeyCode();
    if (intro != nullptr)
    {
        if ((code == juce::KeyPress::backspaceKey || code == juce::KeyPress::deleteKey) && introSeconds > 0.0)
            removeIntroMusic();
        skipIntro();
        return true;
    }
    if (tutorial != nullptr)
    {
        if (key == juce::KeyPress::escapeKey)
            closeTutorial();
        return true;   // в обучении остальные клавиши молчат
    }
    if (key == juce::KeyPress::escapeKey && setEnd != nullptr)
    {
        showSetEnd (false);
        return true;
    }

    if (code == juce::KeyPress::leftKey)  { selectSong (songIndex - 1); return true; }
    if (code == juce::KeyPress::rightKey) { selectSong (songIndex + 1); return true; }
    if (code == juce::KeyPress::upKey)    { editSong (5.0, 0); return true; }
    if (code == juce::KeyPress::downKey)  { editSong (-5.0, 0); return true; }

    // буквы — в обеих раскладках
    const auto ch = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());
    auto is = [ch] (juce::juce_wchar lat, juce::juce_wchar cyr) { return ch == lat || ch == cyr || ch == cyr - 0x20; };
    if (ch == '[' || is (0, 0x445)) { editSong (0.0, -1); return true; }                 // [ или х
    if (ch == ']' || is (0, 0x44a)) { editSong (0.0, +1); return true; }                 // ] или ъ
    if (is ('m', 0x44c)) { stage.onToggleMetronome(); return true; }                     // m или ь
    if (is ('s', 0x44b)) { stage.onToggleCues(); return true; }                          // s или ы
    if (is ('t', 0x435)) { stage.onToggleTheme(); return true; }                         // t или е
    if (is ('p', 0x437)) { openSetlist(); return true; }                                 // p или з
    if (is ('h', 0x440)) { openTutorial(); return true; }                                // h или р
    if (is ('i', 0x448)) { replayIntro(); return true; }                                 // i или ш
    if (key.getModifiers().isCommandDown() && (code == ',' || ch == 0x431))              // ⌘, или ⌘б
    {
        openAudioSettings();
        return true;
    }
    return false;
}

juce::String MainComponent::cueText (const NextStep& s, const Engine::View& v) const
{
    const auto& song = setlist[songIndex];
    auto layerName = [&song] (int i) { return accusative (song.layers[juce::jlimit (0, song.layers.size() - 1, i)].name); };
    switch (s.step)
    {
        case Step::start:    return txt ("Старт: отсчёт и запись ") + layerName (0);
        case Step::countIn:  return v.countIn ? txt ("Отсчёт — дальше сразу запись ") + layerName (0) : txt ("Финал — петля гаснет");
        case Step::record:   return s.afterClose ? txt ("Следом ") + layerName (s.layer) + txt (" — сразу после этого круга")
                                                 : txt ("Записать ") + layerName (s.layer);
        case Step::breakBar: return s.afterClose ? txt ("Брейк на такт — после этого круга") : txt ("Брейк на такт");
        case Step::finale:   return s.afterClose ? txt ("Финал — после этого круга") : txt ("Финал в конце квадрата");
        case Step::nextSong:
            return songIndex + 1 >= setlist.size() ? txt ("Сет пройден — снова с первой песни")
                                                   : txt ("Следующая песня: ") + setlist[songIndex + 1].title;
    }
    return {};
}

void MainComponent::timerCallback()
{
    const double t = now();

    // фокус у окна — значит, клавиши наши (кроме открытых диалогов: у них своё окно)
    if (auto* peer = getPeer())
        if (peer->isFocused() && ! hasKeyboardFocus (true))
            grabKeyboardFocus();

    auto v = engine.view();
    tutorialGone.reset();
    engine.collectGarbage();

    if (intro != nullptr && ! intro->begun() && (v.ready || t - introCreatedAt > 1.5))
    {
        intro->begin (t);
        if (introSeconds > 0.0) engine.playClip();
        else engine.playCue (Cue::jingle);
    }

    if (t - lastReloadCheck > 1.0)
    {
        lastReloadCheck = t;
        if (setlist.reloadIfChanged())
        {
            songIndex = juce::jlimit (0, juce::jmax (0, setlist.size() - 1), songIndex);
            if (! v.running) engine.configure (setlist[songIndex].config());
            hint (setlist.lastError().isNotEmpty() ? setlist.lastError() : txt ("Сет-лист обновлён"), setlist.lastError().isNotEmpty());
        }
    }

    // пробел: отпустил быстрее 0,8 с — тап; держишь 0,8 с — назад, один раз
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
        if (tutorial != nullptr) tutorial->hold();
        else if (intro == nullptr && setEnd == nullptr) onBack();
    }
    if (! down && spaceDown)
    {
        spaceDown = false;
        if (! holdFired)
        {
            if (intro != nullptr) skipIntro();
            else if (tutorial != nullptr) tutorial->tap();
            else if (setEnd != nullptr) { showSetEnd (false); selectSong (0); }
            else onTap();
        }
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
    if (wasRunning && ! v.running && finaleDone && songIndex + 1 >= setlist.size())
        finaleEndAt = t + 0.8;                                   // последняя песня — экран конца сета
    if (finaleEndAt > 0.0 && t >= finaleEndAt)
    {
        finaleEndAt = -1.0;
        showSetEnd (true);
    }
    wasRunning = v.running;

    const double hold = spaceDown && ! holdFired ? juce::jlimit (0.0, 1.0, (t - spaceDownAt) / kHoldSeconds) : 0.0;
    StageView::Frame f;
    f.v = v;
    f.hold = hold;
    f.now = t;
    f.setlist = &setlist;
    f.songIndex = songIndex;
    f.cue = cueText (nextStep (v, breakDone, finaleDone), v);
    f.hint = t < hintUntil ? hintText : juce::String();
    stage.setFrame (f);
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
}

void MainComponent::openSetlist()
{
    if (! setlist.file().existsAsFile())
        setlist.save();
    if (! setlist.file().startAsProcess())
        setlist.file().revealToUser();
    hint (txt ("Правь setlist.json и сохраняй — приложение подхватит само"), false);
}
} // namespace tl
