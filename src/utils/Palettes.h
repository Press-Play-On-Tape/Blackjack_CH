#pragma once

#include <stdint.h>

namespace Palettes {

    // The game's colours, in RGB444: GAME in scripts/palette.py (make_art.py
    // checks that they agree). They are in the order of CHGame's house colours
    // (chgame/Palette.h: WHITE, RED, GOLD ...) as far as the library's particles
    // and banners use them.
    static const uint16_t Game[16] = {
        0x000,      //  0 black
        0xFFF,      //  1 white
        0x042,      //  2 felt dark
        0x053,      //  3 felt
        0x285,      //  4 felt light
        0xBBC,      //  5 silver
        0xE22,      //  6 red
        0x812,      //  7 wine
        0xFC2,      //  8 gold
        0xB62,      //  9 wood
        0x39F,      // 10 blue
        0x138,      // 11 navy
        0xFB8,      // 12 skin
        0xD85,      // 13 tan
        0x521,      // 14 brown
        0xF0F,      // 15 clear in the sprites; what the code draws in it glows
    };

    // The splash screen's own colours, Regicide's: SPLASH in scripts/palette.py.
    static const uint16_t Splash[16] = {
        0x000,      //  0 black
        0xFFF,      //  1 white
        0x00F,      //  2 blue
        0x29F,      //  3 light blue
        0xF04,      //  4 red
        0xF91,      //  5 orange
        0xFF1,      //  6 yellow
        0x174,      //  7 dark green
        0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000,
        0xF0F,      // 15 clear: never drawn
    };

    namespace SplashColour {
        constexpr uint8_t White = 1;
    }

}

// The game's colours by name (Palettes::Game), for what the code draws itself.
namespace Colour {

    constexpr uint8_t Black = 0;
    constexpr uint8_t White = 1;
    constexpr uint8_t FeltDark = 2;
    constexpr uint8_t Felt = 3;
    constexpr uint8_t FeltLight = 4;
    constexpr uint8_t Silver = 5;
    constexpr uint8_t Red = 6;
    constexpr uint8_t Wine = 7;
    constexpr uint8_t Gold = 8;
    constexpr uint8_t Wood = 9;
    constexpr uint8_t Blue = 10;
    constexpr uint8_t Navy = 11;
    constexpr uint8_t Skin = 12;
    constexpr uint8_t Tan = 13;
    constexpr uint8_t Brown = 14;
    constexpr uint8_t Glow = 15;        // its colour changes every frame (updateGlow())

}
