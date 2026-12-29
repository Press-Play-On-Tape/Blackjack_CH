#include "Blackjack.h"

using namespace Constants;


// ----------------------------------------------------------------------------
//  The table top and the wall (art/Tile_*.png), from one row of the screen to another.
//
void drawTile(const uint32_t *tile, int16_t top, int16_t bottom) {

    uint32_t *to = reinterpret_cast<uint32_t *>(gfx_fb + top * GFX_FB_STRIDE);

    for (int16_t y = top; y < bottom; y++) {
        const uint32_t *from = tile + (y % Images::Tile_Felt_Height) * 4;
        for (uint8_t x = 0; x < GFX_FB_STRIDE / 4; x++) *to++ = from[x & 3];
    }

}

static_assert(Images::Tile_Felt_Height == Images::Tile_Wall_Height, "drawTile() needs them the same height");


// ----------------------------------------------------------------------------
//  Cards. A face is the blank card, its rank, a small suit and, below, a large
//  one or the jack, queen or king.
//
// The ranks are drawn in black: this is for the red suits.
static const uint8_t RedRank[16] = { Colour::Red, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

static constexpr int16_t HalfWidth = Layout::CardWidth / 2, HalfHeight = Layout::CardHeight / 2;

// A piece of a card, at x, y on it. The card's middle is at cx, cy.
static void drawPiece(const uint8_t *image, int16_t x, int16_t y, int16_t cx, int16_t cy, uint8_t angle, const uint8_t *remap = nullptr) {

    if (angle == 0)     sprite4(image, cx - HalfWidth + x, cy - HalfHeight + y, remap);
    else                spriteRot(image, HalfWidth - x, HalfHeight - y, cx, cy, angle, 256, remap);

}

// Turning over: step 0 is its back, 6 its face.
static void drawCard(uint8_t card, int16_t cx, int16_t cy, uint8_t step, uint8_t angle) {

    constexpr uint8_t Jack = 10;

    if (step == 0)                          { drawPiece(Images::Card_Back, 0, 0, cx, cy, angle); return; }
    if (step <= Images::Card_Flip_Frames)   { drawPiece(Images::Card_Flip[step - 1], 0, 0, cx, cy, angle); return; }

    const uint8_t suit = cardSuit(card), rank = cardRank(card);

    drawPiece(Images::Card_Front, 0, 0, cx, cy, angle);
    drawPiece(Images::Card_Ranks[rank], 2, 2, cx, cy, angle, suit < 2 ? RedRank : nullptr);
    drawPiece(Images::Card_Suits_Small[suit], 2, 10, cx, cy, angle);

    if (rank >= Jack)   drawPiece(Images::Card_Faces[rank - Jack], 7, 13, cx, cy, angle);
    else                drawPiece(Images::Card_Suits[suit], 8, 14, cx, cy, angle);

}

int16_t getHandCentre(uint8_t hand) {

    if (hand == House)          return Layout::HouseX;
    if (!game.hasSecondHand())  return Layout::HandX;
    return Layout::HandX + (hand == First ? -Layout::SplitX : Layout::SplitX);

}

void getCardSlot(uint8_t hand, uint8_t index, int16_t &x, int16_t &y) {

    constexpr int16_t Sideways = Layout::CardHeight - Layout::CardWidth;    // this much wider

    if (game.phase == Phase::Collect) { x = -20; y = Layout::HouseY + HalfHeight; return; }

    const Hand &h = game.hands[hand];
    const int16_t room = (hand == House ? Layout::HouseRoom : game.hasSecondHand() ? Layout::SplitRoom : Layout::HandRoom)
                       - Layout::CardWidth - (h.sideways ? Sideways : 0);
    const int16_t gaps = h.count > 1 ? h.count - 1 : 1;             // room for two from the start, so the first doesn't move for the second
    const int16_t step = room / gaps < Layout::CardSpread ? room / gaps : Layout::CardSpread;
    const int16_t width = Layout::CardWidth + gaps * step + (h.sideways ? Sideways : 0);

    x = getHandCentre(hand) - width / 2 + HalfWidth + index * step;
    y = (hand == House ? Layout::HouseY : Layout::HandY) + HalfHeight;

    if (h.sideways && index > 0 && index == h.count - 1) { x += 4; y += 2; }
    if (hand != House && game.hasSecondHand() && game.active != House && hand != game.active) y += Layout::WaitingDrop;

    // He lifts it to look.

    if (hand == House && index == 0 && game.phase == Phase::Peek) y -= 4;

}

// The hand's worth, on a plate over the foot of its cards.
static void renderWorth(uint8_t hand) {

    const Hand &h = game.hands[hand];
    Hand turned = h;

    for (turned.count = 0; turned.count < h.count && shown[hand][turned.count].turn == Turned; turned.count++) { }
    if (turned.count < 2 || game.phase == Phase::Collect) return;

    char text[6];
    const bool bust = turned.isBust(), playing = game.phase == Phase::Play && hand == game.active;

    if (bust)                           fmtStr(text, "BUST");
    else if (turned.isBlackjack())      fmtStr(text, "BJ");
    else                                fmtInt(text, turned.getValue());

    int16_t x, y;
    getCardSlot(hand, 0, x, y);
    const int16_t width = text35Width(text) + 7;
    x = getHandCentre(hand) - width / 2;
    y += HalfHeight - 4;

    fillRound(x, y, width, Layout::PlateHeight, 2, bust ? Colour::Wine : turned.getValue() == 21 ? Colour::Wood : Colour::Black);
    roundRect(x, y, width, Layout::PlateHeight, 2, playing ? Colour::Glow : bust ? Colour::Red : hand == House ? Colour::Blue : Colour::Gold);
    text35(x + 4, y + 2, text, Colour::White);

}

static void renderHand(uint8_t hand) {

    const Hand &h = game.hands[hand];

    for (uint8_t i = 0; i < h.count; i++) {

        const ShownCard &card = shown[hand][i];
        int16_t x, y;
        getCardSlot(hand, i, x, y);

        // It spins on its way.

        const int16_t dx = card.x / 16 - x, dy = card.y / 16 - y;
        const int16_t away = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
        const uint8_t spin = card.turn == 0 && away > 2 && game.phase != Phase::Peek ? away * 3 : 0;
        const uint8_t angle = (h.sideways && i > 0 && i == h.count - 1 ? 64 : 0) + spin;

        drawCard(h.cards[i], card.x / 16, card.y / 16, card.turn / Flip_Step, angle);

    }

    renderWorth(hand);

}


// ----------------------------------------------------------------------------
//  The dealers: both have the same head and suit.
//
void drawDealer(int16_t x, int16_t y, Mood face, bool talking) {

    const uint16_t t = chgame.frameCount;
    const bool blink = (t % 170) < 6;

    if (talking && ((t / 16) & 1)) y++;             // he nods
    sprite4(cookie.data.mario ? Images::Dealer_Mario : Images::Dealer, x, y);

    const uint8_t brows = face == Mood::Angry ? 1 : face == Mood::RaisedEye ? 2 : 0;

    if (cookie.data.mario) {
        sprite4(Images::Dealer_Mario_Face[blink ? 3 : brows], x + 10, y + 9);
        return;
    }

    static const uint8_t Talk[4] = { 0, 3, 4, 5 };
    const uint8_t mouth = talking ? Talk[(t / 8) % 4] : face == Mood::Happy ? 1 : face == Mood::Sad || face == Mood::Angry ? 2 : 0;

    sprite4(Images::Dealer_Brows[brows], x + 12, y + 11);
    sprite4(Images::Dealer_Eyes[blink ? 1 : 0], x + 12, y + 17);
    sprite4(Images::Dealer_Mouth[mouth], x + 17, y + 27);

}

// His bubble, to the left of him: the tail points to him.
static void renderSpeech() {

    constexpr int16_t Right = 85, LineHeight = 8, Middle = 18;
    constexpr uint8_t MaxLines = 3, MaxLength = 20;

    if (speech.frames == 0) return;

    char lines[MaxLines][MaxLength + 1];
    uint8_t count = 0, length = 0;
    int16_t width = 0;

    for (const char *c = speech.text; ; c++) {
        if (*c && *c != '\n') { if (length < MaxLength) lines[count][length++] = *c; continue; }
        lines[count][length] = 0;
        const int16_t w = textWidth(lines[count]);
        if (w > width) width = w;
        count++;
        length = 0;
        if (!*c || count == MaxLines) break;
    }

    width += 8;
    const int16_t height = count * LineHeight + 5;
    const int16_t x = Right - width;
    const int16_t y = Middle - height / 2;

    fillRound(x + 1, y + 1, width, height, 3, Colour::Black);           // its shadow
    fillRound(x, y, width, height, 3, Colour::White);
    roundRect(x, y, width, height, 3, Colour::Black);
    sprite4(Images::Bubble_Tail, Right - 11, y + height - 1);

    for (uint8_t i = 0; i < count; i++) printCentred(lines[i], x + width / 2, y + 3 + i * LineHeight, Colour::Black);

}

// The sign on the wall: its bulbs chase each other round, faster when you win.
static void renderSign() {

    constexpr int16_t X = Layout::SignX, Y = Layout::SignY, Gap = 6;
    constexpr int16_t Right = X + Images::Wall_Sign_Width - 4, Bottom = Y + Images::Wall_Sign_Height - 4;

    sprite4(Images::Wall_Sign, X, Y);

    const uint8_t phase = chgame.frameCount / (fx::bannerActive() ? 4 : 14);
    uint8_t bulb = 0;

    const auto light = [&](int16_t x, int16_t y) {
        gfx_fillRect(x, y, 2, 2, (bulb++ + phase) % 3 == 0 ? Colour::Glow : Colour::Brown);
    };

    for (int16_t x = X + 2; x < Right; x += Gap)            light(x, Y + 2);
    for (int16_t y = Y + 2; y < Bottom; y += Gap)           light(Right, y);
    for (int16_t x = Right; x > X + 2; x -= Gap)            light(x, Bottom);
    for (int16_t y = Bottom; y > Y + 2; y -= Gap)           light(X + 2, y);

}

void drawSuits(int16_t y) {

    constexpr int16_t Step = 12;

    fillRound(10, y, 108, 11, 3, Colour::White);
    roundRect(10, y, 108, 11, 3, Colour::Black);
    gfx_setClip(12, y, 104, 11);

    const int16_t along = (chgame.frameCount / 3) % (Step * 4);
    for (int16_t i = -4; i < 9; i++) sprite4(Images::Card_Suits[i & 3], 14 + i * Step + along, y + 2);

    gfx_resetClip();

}


// ----------------------------------------------------------------------------
//  The money.
//
static void drawPlate(int16_t y, uint8_t fill, uint8_t edge, const char *label, int16_t amount) {

    char text[8];
    fmtMoney(text, amount);

    fillRound(Layout::PlatesX, y, Layout::PlateWidth, Layout::PlateHeight, 2, fill);
    roundRect(Layout::PlatesX, y, Layout::PlateWidth, Layout::PlateHeight, 2, edge);
    text35(Layout::PlatesX + 3, y + 2, label, Colour::Silver);
    text35(Layout::PlatesX + Layout::PlateWidth - 3 - text35Width(text), y + 2, text, Colour::White);

}

static void renderPlates() {

    text35s(Layout::PlatesX + (Layout::PlateWidth - text35Width("PURSE")) / 2, Layout::PurseY - 7, "PURSE", Colour::Gold);
    drawPlate(Layout::PurseY, Colour::Black, shownPurse != game.purse ? Colour::Glow : Colour::Gold, "", shownPurse);
    drawPlate(Layout::BetY, Colour::Wine, Colour::Red, "BET", game.getTotalBet());
    if (game.insurance) drawPlate(Layout::InsuranceY, Colour::Navy, Colour::Blue, "INS", game.insurance);

}

void getChipSlot(const Chip &chip, int16_t &x, int16_t &y) {

    constexpr uint8_t High = 5;                     // chips in a stack
    static const int8_t Stacks[MaxChips / High] = { -8, 8, -23, 23 };

    x = Layout::PlatesX + 10;

    switch (chip.to) {

        case Chip::Pile:
            x = Layout::SpotX + Images::Bet_Spot_Width / 2 - 7 + Stacks[chip.place / High];
            y = Layout::SpotY + 14 - (chip.place % High) * 3 - (chip.place / High < 2 ? 0 : 3);
            break;

        case Chip::Tray:            x = 2 + chip.kind * 17; y = Layout::ButtonsY; break;
        case Chip::Insurance:       y = Layout::InsuranceY - 3; break;
        default:                    y = Layout::BetY - 3; break;

    }

}

static void renderChips() {

    // From the bottom of the pile.

    for (uint8_t place = 0; place < MaxChips; place++) {
        for (const Chip &chip : chips) {
            if (chip.to != Chip::Nowhere && chip.place == place) sprite4(Images::Chips[chip.kind], chip.x / 16, chip.y / 16);
        }
    }

}


// ----------------------------------------------------------------------------
//  The buttons (art/Button_*.png and art/Chips.png), in a row across the middle.
//
static const uint8_t *getButtonImage(Button button) {

    static const uint8_t * const Pictures[] = {     // in the order of Button, after the chips
        Images::Button_Play, Images::Button_Clear, Images::Button_Skip, Images::Button_OK,
        Images::Button_Hit, Images::Button_Stand, Images::Button_Double, Images::Button_Split,
        Images::Button_Continue, Images::Button_Quit,
    };

    const uint8_t i = static_cast<uint8_t>(button);
    return i < 4 ? Images::Chips[i] : Pictures[i - 4];

}

int16_t getButtonX(uint8_t index) {

    constexpr int16_t Gap = 2;

    Button buttons[MaxButtons];
    const uint8_t count = getButtons(buttons);
    int16_t before = 0, all = -Gap;

    for (uint8_t i = 0; i < count; i++) {
        const int16_t width = getButtonImage(buttons[i])[0] + Gap;      // (an image starts with its width)
        if (i < index) before += width;
        all += width;
    }

    return (Layout::Screen - all) / 2 + before;

}

static void renderButtons() {

    // One that can't be used sinks into the felt.

    static const uint8_t Sunk[16] = {
        Colour::FeltDark, Colour::FeltLight, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 15
    };

    Button buttons[MaxButtons];
    const uint8_t count = getButtons(buttons);

    for (uint8_t i = 0; i < count; i++) {

        const uint8_t *image = getButtonImage(buttons[i]);
        const int16_t x = getButtonX(i);

        if (!isEnabled(buttons[i]))     { sprite4(image, x, Layout::ButtonsY, Sunk); continue; }
        if (i != cursor)                { sprite4(image, x, Layout::ButtonsY); continue; }

        const int16_t y = Layout::ButtonsY - 1 - (fx::isin(chgame.frameCount * 6) > 0 ? 1 : 0);
        const bool chip = static_cast<uint8_t>(buttons[i]) < 4;
        sprite4(image, x, y);
        roundRect(x - 1, y - 1, image[0] + 2, image[1] + 2, chip ? 4 : 2, Colour::Glow);

    }

}


// ----------------------------------------------------------------------------
//  All of it.
//
void renderTable() {

    drawTile(Images::Tile_Wall, 0, Layout::RailY);
    drawTile(Images::Tile_Felt, Layout::RailY, Layout::Screen);

    renderSign();
    drawDealer(Layout::DealerX, Layout::DealerY, mood, speech.frames > 0);
    sprite4(Images::Table_Rail, 0, Layout::RailY);
    dither(0, Layout::TableY, Layout::Screen, 2, Colour::Black, 0);

    sprite4(Images::Table_Print, Layout::PrintX, Layout::PrintY);
    if (game.phase == Phase::Bet) sprite4(Images::Bet_Spot, Layout::SpotX, Layout::SpotY);

    sprite4(Images::Deck, Layout::ShoeX + 1, Layout::ShoeY + 1);
    sprite4(Images::Card_Back, Layout::ShoeX, Layout::ShoeY);

    renderPlates();
    renderButtons();
    renderChips();

    renderHand(House);

    // The hand being played is in front.

    const uint8_t front = game.active == Second ? Second : First;
    renderHand(First + Second - front);
    renderHand(front);

    renderSpeech();

    fx::drawParticles();
    fx::drawFloats();
    fx::drawBanner();
    fx::applyShake(0, Layout::Screen - 1);

}

void renderPause(uint8_t option) {

    constexpr int16_t X = 24, Y = 44, Width = 80, Height = 46;

    renderTable();

    dither(0, 0, Layout::Screen, Layout::Screen, Colour::Black, 0);
    fillRound(X, Y, Width, Height, 3, Colour::Black);
    roundRect(X, Y, Width, Height, 3, Colour::Glow);
    roundRect(X + 2, Y + 2, Width - 4, Height - 4, 2, Colour::Wood);

    printCentred("PAUSED", Layout::Screen / 2, Y + 6, Colour::Gold);

    static const char * const Options[2] = { "RESUME", "MAIN MENU" };
    for (uint8_t i = 0; i < 2; i++) {
        const int16_t y = Y + 19 + i * 12;
        print(Options[i], X + 20, y, i == option ? Colour::Glow : Colour::Silver);
        if (i == option) drawPointer(X + 10, y + 1);
    }

}
