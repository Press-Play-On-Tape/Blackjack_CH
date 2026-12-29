#pragma once

#include <CHGame.h>
#include <CHGfx.h>
#include <stdint.h>

#include "entities/Cookie.h"
#include "fx/Fx.h"
#include "images/Sprites.h"
#include "sounds/Sound.h"
#include "utils/Constants.h"
#include "utils/Enums.h"
#include "utils/Palettes.h"
#include "utils/Random.h"


// --- the game (Blackjack.cpp) -------------------------------------------------------------

extern GameState gameState;
extern uint16_t frameCount;                         // since the screen or the phase began

void game_Setup();
void game_Loop();                                   // a frame: updates it and draws it
void setGameState(GameState state);

static inline bool justPressed(uint8_t button)      { return chgame.justPressed(button); }


// --- the screens: each a frame ----------------------------------------------------------

void splashScreen();
void title();
void instructions();
void play();                                        // Blackjack_Play.cpp
void win();                                         // Blackjack_GameOver.cpp
void lose();


// --- playing (Blackjack_Play.cpp) --------------------------------------------------------------

void newGame();
void resumeGame();

struct ShownCard {                                  // a card's place on the table, on its way to its own
    int16_t x, y;                                   // its middle, in 1/16 pixels
    uint8_t turn;                                   // 0: its back, Constants::Turned: its face
    bool up;                                        // it is to turn over when it gets there
};

extern ShownCard shown[3][Constants::MaxCards];

struct Chip {
    enum To : uint8_t { Nowhere, Pile, Bet, Insurance, Tray };
    int16_t x, y;                                   // its corner, in 1/16 pixels
    uint8_t kind;                                   // a frame of art/Chips.png
    To to;
    uint8_t place;                                  // in the pile, from the bottom
};

constexpr uint8_t MaxChips = 20;
extern Chip chips[MaxChips];

extern Mood mood;                                   // the dealer's
extern int16_t shownPurse;                          // on its way to game.purse
extern uint8_t settling;                            // the hand whose result is showing (Phase::Settle)

struct Speech {                                     // the dealer's bubble
    const char *text;
    uint8_t frames;                                 // left to show it (255: until something else happens)
};

extern Speech speech;

constexpr uint8_t MaxButtons = 6;
extern uint8_t cursor;                              // the button chosen
uint8_t getButtons(Button *buttons);                // for the phase the game is in: how many
bool isEnabled(Button button);


// --- the table (Blackjack_Render.cpp) ---------------------------------------------------------------

void renderTable();                                 // all of it, for the phase the game is in
void renderPause(uint8_t option);
void drawTile(const uint32_t *tile, int16_t top, int16_t bottom);       // across the screen
void drawDealer(int16_t x, int16_t y, Mood mood, bool talking);
void drawSuits(int16_t y);                          // the band of suits going by

void getCardSlot(uint8_t hand, uint8_t index, int16_t &x, int16_t &y);  // the middle of the card
int16_t getHandCentre(uint8_t hand);
void getChipSlot(const Chip &chip, int16_t &x, int16_t &y);             // its corner
int16_t getButtonX(uint8_t index);


// --- words (Blackjack_Text.cpp), in the font of art/Font.png --------------------------------------------

int16_t textWidth(const char *text);
void print(const char *text, int16_t x, int16_t y, uint8_t colour);
void printCentred(const char *text, int16_t centre, int16_t y, uint8_t colour);
void printOutlined(const char *text, int16_t x, int16_t y, uint8_t colour);

void drawPointer(int16_t x, int16_t y);             // the heart by a menu's choice
void drawPressA(int16_t y);
