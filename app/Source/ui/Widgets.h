#pragma once

#include <functional>

#include "ui/Theme.h"

namespace tl
{
/**
    Кнопка-блок брендбука: уступ снизу, нажатая опускается на 4 px, наведение — латунная рамка внутрь,
    недоступная — шахматкой. Фокус клавиатуры не берёт никогда: пробел на любом экране уходит в сценарий
    песни и кнопку нажать не может. Подсказка (с клавишей) — во всплывающем окне при наведении.
*/
class PixelButton final : public juce::Button
{
public:
    enum class Style { plain, primary, toggle };

    PixelButton (Theme& theme, const juce::String& label, const juce::String& tooltip = {}, Style style = Style::plain);

    void setLabel (const juce::String& s) { label = s; repaint(); }
    void setIcon (const sprites::Bitmap* b, bool flip = false) { icon = b; flipIcon = flip; repaint(); }
    /** Приглушить шахматкой, но оставить нажимаемой: по нажатию программа объяснит, почему сейчас нельзя. */
    void setDimmed (bool d) { if (d != dimmed) { dimmed = d; repaint(); } }
    /** Горит латунью, как «следующее нажатие», — для кнопки, которая ждёт подтверждения. */
    void setHot (bool h) { if (h != hot) { hot = h; repaint(); } }
    /** Кнопка лежит на строке цвета well — лицо светлее, чтобы не слиться. */
    void setOnWell (bool w) { onWell = w; repaint(); }

    void paintButton (juce::Graphics& g, bool over, bool down) override;

private:
    Theme& theme;
    juce::String label;
    Style style;
    const sprites::Bitmap* icon = nullptr;
    bool flipIcon = false, dimmed = false, hot = false, onWell = false;
};

/** Внешний вид стандартных частей JUCE в стиле брендбука: подсказки, текстовые поля, полосы прокрутки. */
class PixelLook final : public juce::LookAndFeel_V4
{
public:
    explicit PixelLook (Theme& theme);
    /** Тема сменилась — перекрасить цвета, которые JUCE берёт из таблицы. */
    void refresh();

    void drawTooltip (juce::Graphics&, const juce::String& text, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& text, juce::Point<int> screenPos,
                                           juce::Rectangle<int> parentArea) override;
    void fillTextEditorBackground (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical,
                        int thumbStart, int thumbSize, bool over, bool down) override;
    int getDefaultScrollbarWidth() override { return 12; }

private:
    Theme& theme;
};

/** Текстовое поле брендбука: Plex Mono 16, рамка 4 px, латунная в фокусе. */
void styleTextField (juce::TextEditor& ed, const tokens::Palette& p, int maxChars);

namespace px
{
    /** Рамка 4 px по краю блока со ступенькой 4 px — для наведения на кнопку. */
    void notchedFrame4 (juce::Graphics& g, juce::Rectangle<int> r, juce::Colour c);
    /** Полутон шахматкой 4×4 px поверх прямоугольника — «недоступно». */
    void dither (juce::Graphics& g, juce::Rectangle<int> r, juce::Colour c);
}

/**
    Вопрос «точно?» поверх сцены — для того, что во время игры остановит петлю: смена песни, сброс.
    Отвечают мышью или Enter / Esc. Пробел его не трогает и дальше ведёт сценарий: ногой случайно не сбросишь.
*/
class ConfirmView final : public juce::Component, private juce::Timer
{
public:
    ConfirmView (Theme& theme, const juce::String& question, const juce::String& okLabel, std::function<void()> onOk);

    std::function<void()> onClose;   // ответили или передумали — убрать окно
    void accept();
    void cancel();

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    Theme& theme;
    juce::String question;
    std::function<void()> ok;
    PixelButton yes, no;
    double openedAt;
};
} // namespace tl
