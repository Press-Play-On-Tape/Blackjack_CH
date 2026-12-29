#include "Blackjack.h"

using namespace Constants;

static void updateGameOver() {

    if (frameCount > 60 && justPressed(A_BUTTON)) {
        fx::clear();
        Sound::theme();
        setGameState(GameState::Title);
    }

    fx::update();

}

// Two pictures drop in, one after the other, to the middle of the screen.
static void renderHeading(const uint8_t *first, const uint8_t *second) {

    constexpr uint8_t Drop = 36, Between = 14;

    for (uint8_t i = 0; i < 2; i++) {
        const uint8_t *image = i == 0 ? first : second;
        const int16_t since = (int16_t)frameCount - i * Between;
        if (since < 0) continue;
        const int16_t y = 5 + i * 19 - 60 + (60 * fx::ease(fx::OUT_BOUNCE, since < Drop ? since : Drop, Drop)) / 256;
        sprite4(image, (Layout::Screen - image[0]) / 2, y);
    }

}


// ----------------------------------------------------------------------------
//  You broke the bank: $1000.
//
void win() {

    updateGlow(true);
    updateGameOver();
    if (gameState != GameState::Win) { gfx_clear(Colour::Black); return; }

    if (frameCount == 1) audio::led(audio::LED_PARTY);
    if (frameCount % 26 == 1) {
        static const uint8_t Hues[4] = { Colour::Gold, Colour::White, Colour::Red, Colour::Blue };
        fx::burst(fx::SPARK, fx::rndRange(14, 114), fx::rndRange(20, 80), 14, 34, Hues[fx::rnd() & 3]);
    }
    if (frameCount % 40 == 20) fx::fountain(fx::COIN, fx::rndRange(20, 108), 108, 12);

    drawTile(Images::Tile_Wall, 0, Layout::Screen);
    drawDealer(41, 60, Mood::Angry, false);
    sprite4(Images::Table_Rail, 0, 102);
    gfx_fillRect(0, 107, Layout::Screen, 21, Colour::Felt);
    sprite4(Images::Chip_Pile, 0, Layout::Screen - Images::Chip_Pile_Height);
    drawSuits(45);
    renderHeading(Images::Won_1, Images::Won_2);

    fx::drawParticles();
    if (frameCount > 60) {
        fillRound(47, 114, 34, 11, 2, Colour::Black);
        roundRect(47, 114, 34, 11, 2, Colour::Glow);
        drawPressA(117);
    }

}


// ----------------------------------------------------------------------------
//  You are broke. It rains, as on the Arduboy: suits, here.
//
void lose() {

    updateGlow(false);
    updateGameOver();
    if (gameState != GameState::Lose) { gfx_clear(Colour::Black); return; }

    gfx_clear(Colour::Black);

    static const uint8_t Silvered[16] = { Colour::Silver, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };   // the black ones

    for (uint8_t i = 0; i < 16; i++) {
        const uint8_t speed = 1 + (i & 1);
        const int16_t y = (frameCount * speed / 2 + i * 37) % (Layout::Screen + 8) - 8;
        sprite4(Images::Card_Suits_Small[i & 3], (i * 47 + 5) % 124, y, Silvered);
    }

    drawDealer(41, 61, Mood::Happy, false);
    drawTile(Images::Tile_Felt, 107, Layout::Screen);
    sprite4(Images::Table_Rail, 0, 103);
    drawSuits(45);
    renderHeading(Images::Broke_1, Images::Broke_2);

    if (frameCount > 60) drawPressA(115);

}
