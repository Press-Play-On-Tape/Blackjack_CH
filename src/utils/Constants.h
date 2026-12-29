#pragma once

#include <stdint.h>

#include "../images/Sprites.h"

namespace Constants {

    constexpr uint8_t FrameRate = 60;

    constexpr uint8_t First = 0;                    // the hands: yours ..
    constexpr uint8_t Second = 1;                   // .. the other one, if you split
    constexpr uint8_t House = 2;                    // .. and the dealer's
    constexpr uint8_t MaxCards = 12;                // no hand needs more

    constexpr int16_t StartingPurse = 500;
    constexpr int16_t WinningPurse = 1000;
    constexpr uint8_t MaxBet = 200;

    // How long things take, in frames (60 a second).

    constexpr uint8_t Deal_Step = 13;               // from one card dealt to the next
    constexpr uint8_t Flip_Step = 3;                // each of the 7 pictures of a card turning over
    constexpr uint8_t Turned = 7 * Flip_Step;       // .. all of them
    constexpr uint8_t Peek_Length = 64;
    constexpr uint8_t Natural_Length = 90;
    constexpr uint8_t Bust_Length = 80;
    constexpr uint8_t House_Step = 32;              // from one of the dealer's cards to the next
    constexpr uint8_t Settle_Length = 96;           // for each hand
    constexpr uint8_t Collect_Length = 26;
    constexpr uint8_t Say_Length = 90;              // a speech bubble

}

// Where things are on the 128 x 128 screen.
namespace Layout {

    constexpr int16_t Screen = 128;
    constexpr int16_t CardWidth = 17, CardHeight = 24;

    constexpr int16_t DealerX = 83, DealerY = 1;    // before the wall (art/Tile_Wall.png)
    constexpr int16_t SignX = 7, SignY = 6;         // on the wall
    constexpr int16_t RailY = 42;                   // the far edge of the table, art/Table_Rail.png
    constexpr int16_t TableY = RailY + Images::Table_Rail_Height;

    constexpr int16_t ShoeX = 3, ShoeY = 50;        // where the cards come from

    // The hands: the middle of each, its top, and the room it has.
    constexpr int16_t HouseX = 57, HouseY = 50, HouseRoom = 62;
    constexpr int16_t HandX = 64, HandY = 81, HandRoom = 120;
    constexpr int16_t SplitX = 32, SplitRoom = 60;  // two hands: this far either side of the middle
    constexpr int16_t WaitingDrop = 3;              // the hand not being played is a little lower
    constexpr int16_t CardSpread = 18;              // from one card to the next, if there is room

    constexpr int16_t PrintX = 24, PrintY = 47;     // on the felt
    constexpr int16_t SpotX = 24, SpotY = 73;       // the ring for your chips

    constexpr int16_t PlatesX = 91, PlateWidth = 35, PlateHeight = 9;
    constexpr int16_t PurseY = 57, BetY = 68, InsuranceY = 79;

    constexpr int16_t ButtonsY = 113;

}
