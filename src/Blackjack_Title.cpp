#include "Blackjack.h"

enum class Option : uint8_t { Resume, NewGame, Dealer, Sound, Rules, Music, Effects };

static bool soundMenu = false;
static uint8_t chosen = 0;

static constexpr int16_t LogoX = 12, LogoY = 33;
static constexpr int16_t CardsX = LogoX + 23, CardsY = LogoY - 25;             // over the title
static constexpr int16_t SuitsY = 54;
static constexpr int16_t MenuX = 14, MenuY = 69, MenuStep = 9;
static constexpr uint8_t MaxOptions = 5;
static constexpr uint8_t Corners_Slide = 30, Logo_Start = 18, Logo_Drop = 40, Menu_Start = 40, Menu_Slide = 24;


// ----------------------------------------------------------------------------
//  The menu. Resume is there if there is a game to go back to.
//
static uint8_t getOptions(Option *options) {

    uint8_t count = 0;

    if (soundMenu) {
        options[count++] = Option::Music;
        options[count++] = Option::Effects;
    }
    else {
        if (cookie.data.game.phase != Phase::None) options[count++] = Option::Resume;
        options[count++] = Option::NewGame;
        options[count++] = Option::Dealer;
        options[count++] = Option::Sound;
        options[count++] = Option::Rules;
    }

    return count;

}

static const char *getLabel(Option option) {

    switch (option) {
        case Option::Resume:    return "RESUME";
        case Option::NewGame:   return "NEW GAME";
        case Option::Dealer:    return cookie.data.mario ? "DEALER 2" : "DEALER 1";
        case Option::Sound:     return "SOUND";
        case Option::Rules:     return "RULES";
        case Option::Music:     return cookie.data.music ? "MUSIC ON" : "MUSIC OFF";
        default:                return cookie.data.sfx ? "EFFECTS ON" : "EFFECTS OFF";
    }

}

static void choose(Option option) {

    Sound::play(Sound::Effect::Choose);

    switch (option) {

        case Option::Resume:
            resumeGame();
            break;

        case Option::NewGame:
            newGame();
            break;

        case Option::Dealer:
            cookie.data.mario = !cookie.data.mario;
            fx::burst(fx::STAR, 105, 104, 14, 34, Colour::Gold);
            cookie.save();
            break;

        case Option::Sound:
            soundMenu = true;
            chosen = 0;
            break;

        case Option::Rules:
            setGameState(GameState::Instructions);
            break;

        case Option::Music:
            cookie.data.music = !cookie.data.music;
            Sound::apply();
            cookie.save();
            break;

        case Option::Effects:
            cookie.data.sfx = !cookie.data.sfx;
            Sound::play(Sound::Effect::Choose);
            cookie.save();
            break;

    }

}


// ----------------------------------------------------------------------------
//  The pictures: the Arduboy's title, in colour, dropping in.
//
static void renderLogo() {

    if (frameCount < Logo_Start) return;

    const uint16_t in = frameCount - Logo_Start;
    const int16_t y = LogoY - 70 + (70 * fx::ease(fx::OUT_BOUNCE, in < Logo_Drop ? in : Logo_Drop, Logo_Drop)) / 256;

    sprite4(Images::Title_Cards, CardsX, y + CardsY - LogoY);
    sprite4(Images::Title_Logo, LogoX, y);

    if (in < Logo_Drop) return;

    // Every few seconds a gleam crosses it, leaning: a strip for each three rows.

    static const uint8_t Gleam[16] = { 0, 1, 2, 3, 4, 5, Colour::White, Colour::Red, Colour::White, Colour::Gold, 10, 11, 12, 13, 14, 15 };
    const int16_t at = (in - Logo_Drop) % 220 * 3 - 20;

    if (at > Layout::Screen + Images::Title_Logo_Height) return;

    for (int16_t row = 0; row < Images::Title_Logo_Height; row += 3) {
        gfx_setClip(at - row / 2, y + row, 10, 3);
        sprite4(Images::Title_Logo, LogoX, y, Gleam);
    }

    gfx_resetClip();

}

void title() {

    Option options[MaxOptions];
    const uint8_t count = getOptions(options);
    if (chosen >= count) chosen = 0;


    // The buttons ..

    if (justPressed(UP_BUTTON) && chosen > 0)               { chosen--; Sound::play(Sound::Effect::Click); }
    if (justPressed(DOWN_BUTTON) && chosen < count - 1)     { chosen++; Sound::play(Sound::Effect::Click); }

    if (justPressed(B_BUTTON) && soundMenu) {
        soundMenu = false;
        chosen = 0;
        Sound::play(Sound::Effect::Click);
    }
    else if (justPressed(A_BUTTON) && frameCount > 1) {
        choose(options[chosen]);
        if (gameState != GameState::Title) chosen = 0;
        return;                                             // the menu may have changed: draw it next frame
    }


    updateGlow(false);
    drawTile(Images::Tile_Felt, 0, Layout::Screen);

    const uint16_t in = frameCount < Corners_Slide ? frameCount : Corners_Slide;
    const int16_t away = 80 - (80 * fx::ease(fx::OUT_CUBIC, in, Corners_Slide)) / 256;
    sprite4(Images::Title_Corner_Top, Layout::Screen - Images::Title_Corner_Top_Width + away, 0);
    sprite4(Images::Title_Corner_Bottom, -away, Layout::Screen - Images::Title_Corner_Bottom_Height);

    drawDealer(83, 86, chosen == 0 ? Mood::Happy : Mood::Calm, false);
    drawSuits(SuitsY);
    renderLogo();

    const uint16_t slideIn = frameCount < Menu_Start ? 0 : frameCount - Menu_Start < Menu_Slide ? frameCount - Menu_Start : Menu_Slide;
    const int16_t slide = 256 - fx::ease(fx::OUT_BACK, slideIn, Menu_Slide);

    const Option *option = options;
    for (uint8_t i = 0; i < count; i++, option++) {
        const int16_t x = MenuX - (slide * (80 + i * 16)) / 256;
        const int16_t y = MenuY + (MaxOptions - count) * MenuStep / 2 + i * MenuStep;
        printOutlined(getLabel(*option), x, y, i == chosen ? Colour::Glow : Colour::White);
        if (i == chosen) drawPointer(x - 9, y + 1);
    }

    fx::update();
    fx::drawParticles();

}
