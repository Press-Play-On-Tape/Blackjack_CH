#pragma once

#include <stdint.h>

// The game's sounds (the tables are in Sounds.h, compiled in Sound.cpp alone).
namespace Sound {

    enum class Effect : uint8_t {
        Click, Choose, Chip, Deal, Flip, Wrong, Tally, Yours, Mine, Push, Bust, Blackjack, Win, Lose, COUNT
    };

    void begin();
    void apply();                       // the cookie's settings have changed
    void play(Effect effect);
    void play(Effect effect, uint8_t semitones);    // raised in pitch
    void theme();                       // from the start

}
