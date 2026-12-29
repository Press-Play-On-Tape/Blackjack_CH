#include "Sound.h"
#include "Sounds.h"
#include "../entities/Cookie.h"

namespace Sound {

    static_assert(Sounds::EFFECT_COUNT == static_cast<uint8_t>(Effect::COUNT), "one for each Effect");

    void begin() {

        audio::begin(Sounds::EFFECTS, Sounds::EFFECT_COUNT, true);
        apply();

    }

    void apply() {

        audio::setMusic(cookie.data.music ? audio::ARPEGGIO : audio::MUSIC_OFF);

    }

    void play(Effect effect)                        { if (cookie.data.sfx) audio::sfx(effect); }
    void play(Effect effect, uint8_t semitones)     { if (cookie.data.sfx) audio::sfx(effect, semitones); }
    void theme()                                    { audio::melody(Sounds::THEME, true); }

}
