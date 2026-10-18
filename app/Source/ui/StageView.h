#pragma once

#include <functional>
#include <vector>

#include "audio/Engine.h"
#include "song/Setlist.h"
#include "ui/DjangoStage.h"
#include "ui/GameStrip.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"

namespace tl
{
/**
    Экран сцены по эталону StageScreen из брендбука: шапка, «сейчас» (счётчик + Джанго на квадрате),
    слои песни, сет-лист, клавиша-пробел. Раскладка подстраивается под высоту окна.
    На стопе в полосе «сейчас» можно поиграть в «Бегом на джем» — клик по Джанго.
*/
class StageView final : public juce::Component, public juce::TooltipClient
{
public:
    explicit StageView (Theme& themeToUse);

    struct Frame
    {
        Engine::View v;
        double hold = 0.0;              // сколько держат пробел, 0…1
        double now = 0.0;               // секунды
        const Setlist* setlist = nullptr;
        const std::vector<bool>* played = nullptr;   // песни сета, которые уже сыграны
        int songIndex = 0;
        juce::String cue;               // что сделает следующий тап
        juce::String hint;              // временная подсказка вместо «По пробелу»
    };
    void setFrame (const Frame& f);

    std::function<void()> onAudioSettings, onToggleTheme, onToggleMetronome, onToggleCues, onHelp, onIntro, onEdit;
    std::function<void()> onTap, onBack, onDjango, onRestartSet;
    std::function<void (int index)> onPickSong;

    /** Части экрана — для подсветки в обучении и для окна «точно?». В координатах этого компонента. */
    enum class Area { header, now, layers, setlist, key };
    juce::Rectangle<int> area (Area a) const;

    /** Где стоит Джанго в покое — для интро. В координатах этого компонента. */
    juce::Point<int> djangoHome() const;
    void setDjangoHidden (bool h) { django.setHidden (h); repaint(); }
    /** Нельзя — Джанго ушибся. */
    void djangoError() { django.error(); }

    // мини-игра в полосе «сейчас»
    void startGame (int best);
    void stopGame();
    bool gameOn() const noexcept { return game.active(); }
    void gamePress() { game.press (frame.now); }
    void gameDuck (bool down) { game.setDuck (down); }
    std::function<void (Cue)> onGameSound;
    std::function<void (int best)> onGameBest;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseMove (const juce::MouseEvent& e) override;
    juce::String getTooltip() override;

private:
    struct Layout
    {
        int gap = 24;
        bool compact = false;
        juce::Rectangle<int> header, mark, title, meter, btnMetro, btnCues, btnTheme, btnAudio, btnHelp;
        juce::Rectangle<int> now, counter, dj, game, btnGameExit, layers;
        juce::Rectangle<int> setlist, setlistBar, rows, btnEdit, btnRestartSet;
        juce::Rectangle<int> key, keyFace, btnBack, holdBar;
    };
    Layout layout() const;

    enum class Spot { none, mark, row, key, django, game };
    Spot spotAt (juce::Point<int> pt, int* row = nullptr) const;
    int firstVisibleRow (const Layout& l) const;

    void paintHeader (juce::Graphics& g, const Layout& l, const tokens::Palette& p);
    void paintNow (juce::Graphics& g, const Layout& l, const tokens::Palette& p);
    void paintLayers (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p);
    void paintSetlist (juce::Graphics& g, const Layout& l, const tokens::Palette& p);
    void paintKey (juce::Graphics& g, const Layout& l, const tokens::Palette& p);
    juce::Rectangle<int> panel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title,
                                const juce::String& aside, const tokens::Palette& p);
    const Song& song() const;

    Theme& theme;
    Frame frame;
    double beatClock = 0.0;
    DjangoStage django;
    GameStrip game;

    PixelButton btnMetro, btnCues, btnTheme, btnAudio, btnHelp, btnEdit, btnRestartSet, btnBack, btnGameExit;
};
} // namespace tl
