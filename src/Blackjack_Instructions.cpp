#include "Blackjack.h"

// The readme's rules, shorter. A line that starts with '#' is a heading.
// They are up to 123 pixels wide, in art/Font.png's letters.
static const char * const Rules[] = {
    "#The Game",
    "You have $500. Turn it into",
    "$1000 to break the bank!",
    "",
    "Get closer to 21 than the",
    "dealer, but not over it.",
    "Picture cards are 10. Aces",
    "are 1 or 11.",
    "",
    "#Betting",
    "Bet from $1 to $200. You",
    "have two cards. So has the",
    "dealer: one is hidden.",
    "",
    "#Your Hand",
    "HIT: have another card.",
    "Over 21, you are bust.",
    "",
    "STAND: keep what you have.",
    "",
    "DOUBLE: double your bet for",
    "just one more card. It is",
    "best with 10 or 11.",
    "",
    "SPLIT: make two hands of a",
    "pair, with a bet on each.",
    "Split aces have one more",
    "card each. Split aces and",
    "eights, but never tens!",
    "",
    "#Insurance",
    "If the dealer shows an ace,",
    "you can bet up to half as",
    "much again that he has a",
    "Blackjack. It pays 2 to 1.",
    "",
    "#Winning",
    "The dealer draws until he",
    "has 17. If you beat him you",
    "win as much as you bet.",
    "",
    "Blackjack, an ace and a",
    "ten or picture, pays 3 to 2.",
    "If you are equal, you keep",
    "your bet: it is a push.",
};

static constexpr int16_t LineHeight = 9;
static constexpr int16_t RulesHeight = sizeof(Rules) / sizeof(Rules[0]) * LineHeight;
static constexpr int16_t LogoHeight = Images::Title_Logo_Height + 10;
static constexpr int16_t Bottom = LogoHeight + RulesHeight + 12 - Layout::Screen;

static int16_t scroll = 0;

void instructions() {

    if (frameCount == 1) scroll = 0;

    if (chgame.pressed(DOWN_BUTTON) && scroll < Bottom)     scroll++;
    if (chgame.pressed(UP_BUTTON) && scroll > 0)            scroll--;

    if (frameCount > 1 && justPressed(A_BUTTON | B_BUTTON)) {
        Sound::play(Sound::Effect::Click);
        setGameState(GameState::Title);
    }

    updateGlow(false);
    drawTile(Images::Tile_Felt, 0, Layout::Screen);

    if (scroll < LogoHeight) sprite4(Images::Title_Logo, 12, 4 - scroll);

    int16_t y = LogoHeight - scroll;

    for (const char *line : Rules) {

        if (y > -LineHeight && y < Layout::Screen) {

            if (line[0] == '#') {
                printOutlined(line + 1, 2, y, Colour::Gold);
                const int16_t x = textWidth(line + 1) + 6;
                gfx_hline(x, y + 4, Layout::Screen - 2 - x, Colour::Wood);
            }
            else {
                printOutlined(line, 2, y, Colour::White);
            }

        }

        y += LineHeight;

    }

    if (chgame.frameCount & 32) {
        if (scroll > 0)         sprite4(Images::Arrow_Up, 119, 2);
        if (scroll < Bottom)    sprite4(Images::Arrow_Down, 119, 122);
    }

}
