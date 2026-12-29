#pragma once

#include <stdint.h>

enum class GameState : uint8_t {
    SplashScreen,
    Title,
    Instructions,
    Play,
    Win,
    Lose,
};

// Where a hand is up to. A saved game is always in one that waits for you:
// Bet, Insurance, PeekOver, Play or HandOver.
enum class Phase : uint8_t {
    None,           // no game
    Bet,            // you choose your bet
    Deal,           // two cards each
    Insurance,      // the dealer shows an ace: do you want any?
    Peek,           // he looks at his other card
    PeekOver,       // .. and has no blackjack
    HouseBlackjack, // .. or has one
    Play,           // you choose: hit, stand, double, split
    Natural,        // you have a blackjack
    Hit,            // a card is on its way to you
    Split,          // a pair becomes two hands
    Bust,           // your hand is over 21
    House,          // the dealer plays
    Settle,         // who won, a hand at a time
    Finish,         // the money is counted
    HandOver,       // go on, or quit?
    Collect,        // the cards go away
};

enum class Outcome : uint8_t {
    Lose,
    Push,
    Win,
    Blackjack,
};

enum class Button : uint8_t {
    Chip_1, Chip_5, Chip_10, Chip_25,
    Play, Clear, Skip, OK,
    Hit, Stand, Double, Split,
    Continue, Quit,
};

enum class Mood : uint8_t {
    Calm,
    Happy,
    Sad,
    Angry,
    RaisedEye,
};
