#include "Blackjack.h"

static constexpr int16_t Space_Width = 3;

static const uint8_t *letter(char c) {

    if (c < '!' || c > 'z') return nullptr;
    const uint8_t *glyph = Images::Font[c - '!'];
    return glyph[0] ? glyph : nullptr;

}

int16_t textWidth(const char *text) {

    int16_t width = 0;

    for (; *text; text++) {
        const uint8_t *image = letter(*text);
        width += image ? image[0] + 1 : Space_Width;
    }

    return width ? width - 1 : 0;

}

void print(const char *text, int16_t x, int16_t y, uint8_t colour) {

    for (; *text; text++) {

        const uint8_t *image = letter(*text);

        if (image) {
            glyph(x, y, image + 1, image[0], colour);
            x += image[0] + 1;
        }
        else {
            x += Space_Width;
        }

    }

}

void printCentred(const char *text, int16_t centre, int16_t y, uint8_t colour) {

    print(text, centre - textWidth(text) / 2, y, colour);

}

void printOutlined(const char *text, int16_t x, int16_t y, uint8_t colour) {

    for (int8_t dy = -1; dy <= 1; dy++) {
        for (int8_t dx = -1; dx <= 1; dx++) {
            if (dx || dy) print(text, x + dx, y + dy, Colour::Black);
        }
    }

    print(text, x, y, colour);

}

void drawPointer(int16_t x, int16_t y) {

    sprite4(Images::Card_Suits_Small[0], x + ((chgame.frameCount / 10) & 1), y);

}

void drawPressA(int16_t y) {

    if (chgame.frameCount & 32) text35s(Layout::Screen / 2 - text35Width("PRESS A") / 2, y, "PRESS A", Colour::White);

}
