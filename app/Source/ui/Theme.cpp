#include "Theme.h"

#if TL_HAS_FONTS
 #include "BinaryData.h"
#endif

namespace tl
{
namespace
{
    juce::Typeface::Ptr pressStart()
    {
       #if TL_HAS_FONTS
        static juce::Typeface::Ptr tf = juce::Typeface::createSystemTypefaceFor (BinaryData::PressStart2P_ttf,
                                                                                  (size_t) BinaryData::PressStart2P_ttfSize);
        return tf;
       #else
        return nullptr;
       #endif
    }

    juce::Typeface::Ptr pixelify()
    {
       #if TL_HAS_FONTS
        static juce::Typeface::Ptr tf = juce::Typeface::createSystemTypefaceFor (BinaryData::PixelifySans_ttf,
                                                                                  (size_t) BinaryData::PixelifySans_ttfSize);
        return tf;
       #else
        return nullptr;
       #endif
    }
}

juce::Font Theme::pixel (float size)
{
    if (auto tf = pressStart())
        return juce::Font (juce::FontOptions (tf).withPointHeight (size));
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size, juce::Font::bold));
}

juce::Font Theme::text (float size, bool semibold)
{
    if (auto tf = pixelify())
        return juce::Font (juce::FontOptions (tf).withPointHeight (size));
    return juce::Font (juce::FontOptions (juce::Font::getDefaultSansSerifFontName(), size,
                                          semibold ? juce::Font::bold : juce::Font::plain));
}

namespace px
{
    void notched (juce::Graphics& g, juce::Rectangle<int> r, int notch, juce::Colour c)
    {
        g.setColour (c);
        const int x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
        if (notch <= 0) { g.fillRect (r); return; }
        if (notch <= 4)
        {
            g.fillRect (x + 4, y, w - 8, h);
            g.fillRect (x, y + 4, w, h - 8);
            return;
        }
        g.fillRect (x + 8, y, w - 16, h);
        g.fillRect (x, y + 8, w, h - 16);
        g.fillRect (x + 4, y + 4, w - 8, h - 8);
    }

    void notchedFrame (juce::Graphics& g, juce::Rectangle<int> r, juce::Colour c)
    {
        g.setColour (c);
        const int x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
        g.fillRect (x + 8, y, w - 16, 4);
        g.fillRect (x + 8, y + h - 4, w - 16, 4);
        g.fillRect (x, y + 8, 4, h - 16);
        g.fillRect (x + w - 4, y + 8, 4, h - 16);
        g.fillRect (x + 4, y + 4, 4, 4);
        g.fillRect (x + w - 8, y + 4, 4, 4);
        g.fillRect (x + 4, y + h - 8, 4, 4);
        g.fillRect (x + w - 8, y + h - 8, 4, 4);
    }

    void bitmap (juce::Graphics& g, const sprites::Bitmap& b, int x, int y, int s, juce::Colour c, bool flip)
    {
        g.setColour (c);
        for (int row = 0; row < b.h; ++row)
        {
            const char* line = b.rows[row];
            int col = 0;
            while (col < b.w)
            {
                if (line[col] == '.') { ++col; continue; }
                const int c0 = col;
                while (col < b.w && line[col] != '.') ++col;
                const int run = col - c0;
                const int left = flip ? b.w - c0 - run : c0;
                g.fillRect (x + left * s, y + row * s, run * s, s);
            }
        }
    }

    juce::Colour djColour (char letter, const tokens::Palette& p)
    {
        switch (letter)
        {
            case 'K': return p.djHair;
            case 'H': return p.djShine;
            case 'F': return p.djSkin;
            case 'S': return p.djSuit;
            case 'W': return p.djShirt;
            case 'E': return p.djEmber;
            case 'B': return p.djWood;
            case 'b': return p.djWoodEdge;
            default:  return juce::Colours::transparentBlack;
        }
    }

    void sprite (juce::Graphics& g, const sprites::Bitmap& b, int x, int y, int s, const tokens::Palette& p, bool flip)
    {
        for (int row = 0; row < b.h; ++row)
        {
            const char* line = b.rows[row];
            int col = 0;
            while (col < b.w)
            {
                const char ch = line[col];
                if (ch == '.') { ++col; continue; }
                const int c0 = col;
                while (col < b.w && line[col] == ch) ++col;
                const int run = col - c0;
                const int left = flip ? b.w - c0 - run : c0;
                g.setColour (djColour (ch, p));
                g.fillRect (x + left * s, y + row * s, run * s, s);
            }
        }
    }

    void label (juce::Graphics& g, const juce::String& s, juce::Rectangle<int> r, float size, juce::Colour c,
                juce::Justification j)
    {
        g.setColour (c);
        g.setFont (Theme::pixel (size));
        g.drawText (s.toUpperCase(), r, j, false);
    }
}
} // namespace tl
