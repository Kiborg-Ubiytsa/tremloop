// Сгенерировано tools/gen.py из design/. Не править руками — правь design/ и перезапусти генератор.

#pragma once

#include <juce_graphics/juce_graphics.h>

namespace tl::tokens
{
    /** Палитра одной темы. Имена — токены из design/tokens.json в camelCase. */
    struct Palette
    {
        juce::Colour bg;
        juce::Colour panel;
        juce::Colour well;
        juce::Colour wellLedge;
        juce::Colour brick;
        juce::Colour frame;
        juce::Colour ink;
        juce::Colour inkDim;
        juce::Colour brass;
        juce::Colour brassLedge;
        juce::Colour onBrass;
        juce::Colour velvet;
        juce::Colour velvetLedge;
        juce::Colour onVelvet;
        juce::Colour neon;
        juce::Colour neonLedge;
        juce::Colour onNeon;
        juce::Colour focus;
        juce::Colour djHair;
        juce::Colour djShine;
        juce::Colour djSkin;
        juce::Colour djSuit;
        juce::Colour djShirt;
        juce::Colour djEmber;
        juce::Colour djSmoke;
        juce::Colour djWood;
        juce::Colour djWoodEdge;
    };

    /** Тема «Клуб». */
    inline const Palette club {
        juce::Colour (0xff120e18u),
        juce::Colour (0xff1e1727u),
        juce::Colour (0xff2b2136u),
        juce::Colour (0xff08060bu),
        juce::Colour (0xff54466bu),
        juce::Colour (0xff705e88u),
        juce::Colour (0xfff3e6c9u),
        juce::Colour (0xffa998bau),
        juce::Colour (0xfff2b33du),
        juce::Colour (0xff9c6a12u),
        juce::Colour (0xff1b1206u),
        juce::Colour (0xffff5d50u),
        juce::Colour (0xffa3261du),
        juce::Colour (0xff1d0907u),
        juce::Colour (0xff42d9c8u),
        juce::Colour (0xff17796fu),
        juce::Colour (0xff04211du),
        juce::Colour (0xfff2b33du),
        juce::Colour (0xff0b0810u),
        juce::Colour (0xff705e88u),
        juce::Colour (0xffe3a276u),
        juce::Colour (0xffd8c49cu),
        juce::Colour (0xfff3e6c9u),
        juce::Colour (0xffff7a2eu),
        juce::Colour (0xffa998bau),
        juce::Colour (0xfff2b33du),
        juce::Colour (0xff9c6a12u)
    };

    /** Тема «Репетиция». */
    inline const Palette day {
        juce::Colour (0xffefe4ccu),
        juce::Colour (0xfffaf3e3u),
        juce::Colour (0xffe3d5b7u),
        juce::Colour (0xffb9a782u),
        juce::Colour (0xffb09872u),
        juce::Colour (0xff857058u),
        juce::Colour (0xff1d1624u),
        juce::Colour (0xff5a4b67u),
        juce::Colour (0xff7a4e00u),
        juce::Colour (0xff3f2800u),
        juce::Colour (0xfffff7e6u),
        juce::Colour (0xffa8221au),
        juce::Colour (0xff5c0f0au),
        juce::Colour (0xfffff4eeu),
        juce::Colour (0xff00625bu),
        juce::Colour (0xff00332fu),
        juce::Colour (0xffeffffcu),
        juce::Colour (0xff7a4e00u),
        juce::Colour (0xff1d1624u),
        juce::Colour (0xff857058u),
        juce::Colour (0xffd39468u),
        juce::Colour (0xff3b2f4au),
        juce::Colour (0xfffaf3e3u),
        juce::Colour (0xffc4421au),
        juce::Colour (0xff5a4b67u),
        juce::Colour (0xffc08a2au),
        juce::Colour (0xff7a4e00u)
    };

    constexpr int space1 = 4;
    constexpr int space2 = 8;
    constexpr int space3 = 12;
    constexpr int space4 = 16;
    constexpr int space6 = 24;
    constexpr int space8 = 32;
    constexpr int space12 = 48;
    constexpr int radius0 = 0;
    constexpr int pixel = 4;
    constexpr int kvadrat = 32;
    constexpr int stroke = 4;
    constexpr int notch1 = 4;
    constexpr int notch2 = 8;

    constexpr float typeCounterSize = 64.0f;
    constexpr float typeDisplaySize = 32.0f;
    constexpr float typeTitleSize = 16.0f;
    constexpr float typeMicroSize = 8.0f;
    constexpr float typeCueSize = 28.0f;
    constexpr float typeLeadSize = 22.0f;
    constexpr float typeBodySize = 16.0f;
    constexpr float typeSmallSize = 14.0f;
}
