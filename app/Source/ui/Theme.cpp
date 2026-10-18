#include "Theme.h"

#if TL_HAS_FONTS
 #include "BinaryData.h"
#endif

namespace tl
{
juce::String upper (const juce::String& s)
{
    juce::String out;
    for (auto p = s.getCharPointer(); ! p.isEmpty();)
    {
        juce::juce_wchar c = p.getAndAdvance();
        if (c >= 'a' && c <= 'z') c -= 32;
        else if (c >= 0x430 && c <= 0x44f) c -= 0x20;
        else if (c == 0x451) c = 0x401;
        out += c;
    }
    return out;
}

juce::String lower (const juce::String& s)
{
    juce::String out;
    for (auto p = s.getCharPointer(); ! p.isEmpty();)
    {
        juce::juce_wchar c = p.getAndAdvance();
        if (c >= 'A' && c <= 'Z') c += 32;
        else if (c >= 0x410 && c <= 0x42f) c += 0x20;
        else if (c == 0x401) c = 0x451;
        out += c;
    }
    return out;
}

namespace
{
   #if TL_HAS_FONTS
    juce::Typeface::Ptr load (const char* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
    }
    juce::Typeface::Ptr pressStart() { static auto tf = load (BinaryData::PressStart2P_ttf, BinaryData::PressStart2P_ttfSize); return tf; }
    juce::Typeface::Ptr plex() { static auto tf = load (BinaryData::PlexMono_ttf, BinaryData::PlexMono_ttfSize); return tf; }
    juce::Typeface::Ptr plexBold() { static auto tf = load (BinaryData::PlexMonoBold_ttf, BinaryData::PlexMonoBold_ttfSize); return tf; }
   #else
    juce::Typeface::Ptr pressStart() { return nullptr; }
    juce::Typeface::Ptr plex() { return nullptr; }
    juce::Typeface::Ptr plexBold() { return nullptr; }
   #endif
}

juce::Font Theme::pixel (float size)
{
    if (auto tf = pressStart())
        return juce::Font (juce::FontOptions (tf).withPointHeight (size));
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size, juce::Font::bold));
}

juce::Font Theme::text (float size, bool semibold)
{
    if (auto tf = semibold ? plexBold() : plex())
        return juce::Font (juce::FontOptions (tf).withPointHeight (size));
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size,
                                          semibold ? juce::Font::bold : juce::Font::plain));
}

namespace px
{
    void notched (juce::Graphics& g, juce::Rectangle<int> r, int notch, juce::Colour c)
    {
        g.setColour (c);
        const int x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
        if (w <= 0 || h <= 0) return;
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
        g.drawText (upper (s), r, j, true);
    }

    void text (juce::Graphics& g, const juce::String& s, juce::Rectangle<int> r, float size, juce::Colour c,
               juce::Justification j, bool semibold, int maxLines)
    {
        g.setColour (c);
        g.setFont (Theme::text (size, semibold));
        if (maxLines <= 1) g.drawText (s, r, j, true);
        else g.drawFittedText (s, r, j, maxLines, 1.0f);
    }

    void stars (juce::Graphics& g, int cx, int cy, int s, double phase, juce::Colour c)
    {
        g.setColour (c);
        const double ang = phase * juce::MathConstants<double>::pi * 4.0;
        for (int k = 0; k < 2; ++k)
        {
            const int sx = cx + (int) std::lround (std::cos (ang + k * juce::MathConstants<double>::pi) * 7.0) * s;
            const int sy = cy + (int) std::lround (std::sin (ang + k * juce::MathConstants<double>::pi) * 2.0) * s;
            g.fillRect (sx, sy - s, s, 3 * s);
            g.fillRect (sx - s, sy, 3 * s, s);
        }
    }

    void button (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& s, bool on, const tokens::Palette& p)
    {
        notched (g, r, 4, on ? p.brassLedge : p.wellLedge);
        notched (g, r.withTrimmedBottom (4), 4, on ? p.brass : p.well);
        label (g, s, r.withTrimmedBottom (4), 16.0f, on ? p.onBrass : p.ink, juce::Justification::centred);
    }
}
} // namespace tl
