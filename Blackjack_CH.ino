// Blackjack, for CHGame.
//
// Turn $500 into $1000 against the house: hit, stand, double, split and insure. The
// original is Press Play On Tape's Arduboy game (its files are kept in original/).
//
// The art is in art/*.png, at the size it is drawn: edit those, then run
// python3 scripts/make_art.py to rebuild src/images/Sprites.*.

// Arduino finds libraries from the sketch's own includes, so both are named here.
#include <CHGame.h>
#include <CHGfx.h>

#include "src/Blackjack.h"

void setup() {

    chgame.boot();
    dbg::begin("BLKJ 1.0");
    gfx_begin(GFX_DIV2, GFX_12BPP);
    pal::init(Palettes::Splash);        // the splash's own colours; the game's come in after it
    pal::setCycling(false);             // 14 and 15 are the game's colours, not FX_A / FX_B
    chgame.setFrameRate(Constants::FrameRate);

    game_Setup();

}

void loop() {

    dbg::poll();
    if (!chgame.nextFrame()) return;
    chgame.pollButtons();               // START held for 3 s leaves for the game menu, from here

    pal::tick();
    audio::update();
    gfx_wait();                         // the last frame has gone: draw this one
    cookie.flush();                     // a changed save is written here, clear of the flush

    game_Loop();

    pal::commit();                      // the colours go out with the frame that needs them
    gfx_flushAsync();

}
