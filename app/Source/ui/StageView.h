#pragma once

#include <functional>

#include "audio/Engine.h"
#include "song/Setlist.h"
#include "ui/DjangoStage.h"
#include "ui/Theme.h"

namespace tl
{
/**
    Экран сцены по эталону StageScreen из брендбука: шапка, «сейчас» (счётчик + Джанго на квадрате),
    слои песни, сет-лист, клавиша-пробел. Раскладка подстраивается под высоту окна.
*/
class StageView final : public juce::Component
{
public:
    explicit StageView (Theme& themeToUse) : theme (themeToUse) {}

    struct Frame
    {
        Engine::View v;
        double hold = 0.0;              // сколько держат пробел, 0…1
        double now = 0.0;               // секунды
        const Setlist* setlist = nullptr;
        int songIndex = 0;
        juce::String cue;               // что сделает следующий тап
        juce::String hint;              // временная подсказка вместо «По пробелу»
    };
    void setFrame (const Frame& f);

    std::function<void()> onAudioSettings, onToggleTheme, onToggleMetronome, onToggleCues, onOpenSetlist;

    /** Части экрана — для подсветки в обучении. В координатах этого компонента. */
    enum class Area { header, now, layers, setlist, key };
    juce::Rectangle<int> area (Area a) const;

    /** Где стоит Джанго в покое — для интро. В координатах этого компонента. */
    juce::Point<int> djangoHome() const;
    void setDjangoHidden (bool h) { django.setHidden (h); repaint(); }

    void paint (juce::Graphics& g) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    struct Layout
    {
        int gap = 24;
        bool compact = false;
        juce::Rectangle<int> header, title, meter, btnMetro, btnCues, btnTheme, btnAudio;
        juce::Rectangle<int> now, counter, dj, layers, setlist, setlistTitle, key;
    };
    Layout layout() const;

    void paintHeader (juce::Graphics& g, const Layout& l, const tokens::Palette& p);
    void paintNow (juce::Graphics& g, const Layout& l, const tokens::Palette& p);
    void paintLayers (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p);
    void paintSetlist (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p);
    void paintKey (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p);
    juce::Rectangle<int> panel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title,
                                const juce::String& aside, const tokens::Palette& p);
    const Song& song() const;

    Theme& theme;
    Frame frame;
    double beatClock = 0.0;
    DjangoStage django;
};
} // namespace tl
