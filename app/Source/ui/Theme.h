#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Generated/Sprites.h"
#include "Generated/Tokens.h"

namespace tl
{
/** Строка из UTF-8 литерала. JUCE не принимает кириллицу через String(const char*). */
inline juce::String txt (const char* utf8) { return juce::String::fromUTF8 (utf8); }

/** Тема и шрифты брендбука. Цвета — только из Generated/Tokens.h. */
class Theme
{
public:
    const tokens::Palette& palette() const noexcept { return day ? tokens::day : tokens::club; }
    bool isDay() const noexcept { return day; }
    void toggle() noexcept { day = ! day; }

    /** Press Start 2P: цифры, метки, кнопки. Только 8, 16, 32, 64. */
    static juce::Font pixel (float size);
    /** Pixelify Sans: всё, что читается фразами. */
    static juce::Font text (float size, bool semibold = false);

private:
    bool day = false;
};

namespace px
{
    /** Прямоугольник со ступенчатыми углами (notch 4 или 8), как в брендбуке. */
    void notched (juce::Graphics& g, juce::Rectangle<int> r, int notch, juce::Colour c);

    /** Рамка 4 px по краю прямоугольника со ступенчатыми углами 8 px. */
    void notchedFrame (juce::Graphics& g, juce::Rectangle<int> r, juce::Colour c);

    /** Однотонная карта: '#' — пиксель цветом c. s — размер арт-пикселя. */
    void bitmap (juce::Graphics& g, const sprites::Bitmap& b, int x, int y, int s, juce::Colour c, bool flip = false);

    /** Спрайт Джанго: буква → токен dj-*. */
    void sprite (juce::Graphics& g, const sprites::Bitmap& b, int x, int y, int s, const tokens::Palette& p, bool flip = false);

    juce::Colour djColour (char letter, const tokens::Palette& p);

    /** Пиксельная надпись капсом. */
    void label (juce::Graphics& g, const juce::String& s, juce::Rectangle<int> r, float size, juce::Colour c,
                juce::Justification j = juce::Justification::centredLeft);
}
} // namespace tl
