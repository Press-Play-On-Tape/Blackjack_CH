#include "Blackjack.h"

GameState gameState = GameState::SplashScreen;
uint16_t frameCount = 0;

void setGameState(GameState state) {

    gameState = state;
    frameCount = 0;

}

void game_Setup() {

    cookie.load();
    Sound::begin();

}

void game_Loop() {

    if (frameCount < 0xFFFF) frameCount++;

    switch (gameState) {
        case GameState::SplashScreen:   splashScreen(); break;
        case GameState::Title:          title(); break;
        case GameState::Instructions:   instructions(); break;
        case GameState::Play:           play(); break;
        case GameState::Win:            win(); break;
        case GameState::Lose:           lose(); break;
    }

}
