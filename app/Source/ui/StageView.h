#pragma once

#include <functional>

#include "audio/Engine.h"
#include "ui/DjangoStage.h"
#include "ui/Theme.h"

namespace tl
{
/**
    Экран сцены по эталону StageScreen из брендбука (1470×956, MacBook Air 13″):
    шапка, «сейчас» (счётчик + Джанго на квадрате), слои, подсказки, клавиша-пробел.
*/
class StageView final : public juce::Component
{
public:
    explicit StageView (Theme& themeToUse) : theme (themeToUse) {}

    /** Раз в кадр из MainComponent. hold — сколько держат пробел, 0…1. */
    void setFrame (const Engine::View& v, double hold, double nowSeconds);

    std::function<void()> onAudioSettings, onToggleTheme, onToggleMetronome;

    void paint (juce::Graphics& g) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    struct Layout
    {
        juce::Rectangle<int> header, now, layers, help, key, btnAudio, btnTheme, btnMetro;
    };
    Layout layout() const;

    void paintHeader (juce::Graphics& g, const Layout& l, const tokens::Palette& p);
    void paintNow (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p);
    void paintLayers (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p);
    void paintHelp (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p);
    void paintKey (juce::Graphics& g, juce::Rectangle<int> r, const tokens::Palette& p);
    void paintButton (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& text, bool on, const tokens::Palette& p);
    juce::Rectangle<int> panel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title,
                                const juce::String& aside, const tokens::Palette& p);

    Theme& theme;
    Engine::View view;
    double hold = 0.0, now = 0.0, beatClock = 0.0;
    DjangoStage django;
};
} // namespace tl
