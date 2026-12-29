#pragma once

#include "Game.h"

// What is remembered: the settings and the game. On CHGame it is a save:: record in
// flash. save() only marks it changed: flush() writes it, clear of the screen's DMA
// (Blackjack_CH.ino).
struct Cookie {

    struct Data {
        bool music;
        bool sfx;
        bool mario;                     // which dealer
        Game game;                      // phase None: there is no game to resume
    };

    Data data;

    void load();
    void save()                         { this->changed = true; }
    void flush();

    private:

        bool changed = false;

};

extern Cookie cookie;
extern Game game;                       // the one being played
