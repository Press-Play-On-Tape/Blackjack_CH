#pragma once

// The effects, and the theme: a twelve-bar blues written for this game, its tune
// alone, for CHGame's one buzzer. (The Arduboy's was noise from a formula, which the
// buzzer can't play.)

#include <CHGame.h>

namespace Sounds {

    AUDIO_STEPS(CLICK)  = { AUDIO_STEP(1200, 0, 14) };
    AUDIO_STEPS(CHOOSE) = { AUDIO_STEP(1320, 0, 30), AUDIO_STEP(1980, 0, 46) };
    AUDIO_STEPS(DEAL)   = { AUDIO_STEP(2600, 900, 22) };
    AUDIO_STEPS(FLIP)   = { AUDIO_STEP(700, 1500, 26) };
    AUDIO_STEPS(CHIP)   = { AUDIO_STEP(2400, 0, 12), AUDIO_REST(14), AUDIO_STEP(3000, 0, 16) };
    AUDIO_STEPS(WRONG)  = { AUDIO_STEP(240, 0, 70), AUDIO_REST(20), AUDIO_STEP(180, 0, 110) };
    AUDIO_STEPS(TALLY)  = { AUDIO_STEP(1400, 1900, 16) };
    AUDIO_STEPS(YOURS)  = { AUDIO_STEP(1047, 0, 50), AUDIO_STEP(1319, 0, 50), AUDIO_STEP(1568, 0, 90) };
    AUDIO_STEPS(MINE)   = { AUDIO_STEP(784, 0, 60), AUDIO_STEP(659, 0, 90) };
    AUDIO_STEPS(PUSH)   = { AUDIO_STEP(880, 0, 60), AUDIO_REST(20), AUDIO_STEP(880, 0, 90) };
    AUDIO_STEPS(BUST)   = { AUDIO_STEP(500, 120, 220), AUDIO_REST(16), AUDIO_STEP(140, 0, 140) };
    AUDIO_STEPS(NATURAL) = { AUDIO_STEP(1047, 0, 60), AUDIO_STEP(1319, 0, 60), AUDIO_STEP(1568, 0, 60), AUDIO_STEP(2093, 0, 70),
                            AUDIO_REST(24), AUDIO_STEP(1568, 0, 60), AUDIO_STEP(2093, 0, 200) };
    AUDIO_STEPS(WIN)    = { AUDIO_STEP(1047, 0, 110), AUDIO_REST(20), AUDIO_STEP(1047, 0, 60), AUDIO_REST(20), AUDIO_STEP(1047, 0, 60), AUDIO_REST(20),
                            AUDIO_STEP(1319, 0, 130), AUDIO_STEP(1568, 0, 130), AUDIO_STEP(2093, 0, 200), AUDIO_STEP(1568, 0, 100), AUDIO_STEP(2093, 0, 440) };
    AUDIO_STEPS(LOSE)   = { AUDIO_STEP(784, 0, 200), AUDIO_REST(20), AUDIO_STEP(740, 0, 200), AUDIO_REST(20), AUDIO_STEP(698, 0, 200), AUDIO_REST(20),
                            AUDIO_STEP(659, 440, 480) };

    // In the order of Sound::Effect.
    static const audio::Effect EFFECTS[] = {
        AUDIO_EFFECT(CLICK, 0),
        AUDIO_EFFECT(CHOOSE, 2),
        AUDIO_EFFECT(CHIP, 2),
        AUDIO_EFFECT(DEAL, 1),
        AUDIO_EFFECT(FLIP, 1),
        AUDIO_EFFECT(WRONG, 2),
        AUDIO_EFFECT(TALLY, 1),
        AUDIO_EFFECT(YOURS, 3),
        AUDIO_EFFECT(MINE, 3),
        AUDIO_EFFECT(PUSH, 3),
        AUDIO_EFFECT(BUST, 3),
        AUDIO_EFFECT(NATURAL, 4),
        AUDIO_EFFECT(WIN, 5),
        AUDIO_EFFECT(LOSE, 5),
    };

    constexpr uint8_t EFFECT_COUNT = sizeof(EFFECTS) / sizeof(EFFECTS[0]);

    // (MIDI note, sixteenths) pairs; 0 is a rest. A bar, sixteen, to a line: swung, 3 and 1.
    static const uint8_t THEME_NOTES[] = {
        72, 3, 75, 1, 76, 3, 79, 1, 81, 3, 79, 1, 76, 4,        // C
        72, 3, 75, 1, 76, 3, 79, 1, 82, 4, 81, 4,
        72, 3, 75, 1, 76, 3, 79, 1, 81, 3, 79, 1, 76, 4,
        84, 3, 82, 1, 79, 4, 0, 8,
        77, 3, 80, 1, 81, 3, 84, 1, 86, 3, 84, 1, 81, 4,        // F
        77, 3, 80, 1, 81, 3, 84, 1, 82, 4, 80, 4,
        72, 3, 75, 1, 76, 3, 79, 1, 81, 3, 79, 1, 76, 4,        // C
        79, 3, 78, 1, 77, 3, 75, 1, 72, 4, 0, 4,
        79, 3, 82, 1, 83, 3, 86, 1, 88, 3, 86, 1, 83, 4,        // G
        77, 3, 80, 1, 81, 3, 84, 1, 82, 3, 80, 1, 77, 4,        // F
        79, 3, 78, 1, 77, 3, 75, 1, 72, 3, 70, 1, 67, 4,        // C
        72, 4, 0, 4, 71, 3, 74, 1, 77, 4,                       // .. and G, back to the start
    };

    static const audio::Melody THEME = { THEME_NOTES, sizeof(THEME_NOTES) / 2, 105, 14 };

}
