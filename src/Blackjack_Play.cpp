#include "Blackjack.h"

using namespace Constants;

ShownCard shown[3][MaxCards] = {};
Chip chips[MaxChips] = {};
Mood mood = Mood::Calm;
int16_t shownPurse = 0;
uint8_t settling = 0;
Speech speech = {};
uint8_t cursor = 0;

static bool paused = false;
static uint8_t pauseOption = 0;
static uint8_t lastChip = 0;                        // the bet starts from the chip you used last

static constexpr uint8_t Amounts[4] = { 1, 5, 10, 25 };
static constexpr int16_t BannerY = 117;                 // where the buttons were
static constexpr uint8_t Always = 255;


// ----------------------------------------------------------------------------
//  Beginnings.
//
static void setPhase(Phase phase) {

    game.phase = phase;
    frameCount = 0;

}

static void say(const char *text, Mood face, uint8_t frames = Say_Length) {

    speech.text = text;
    speech.frames = frames;
    mood = face;

}

static void saveGame() {

    cookie.data.game = game;
    cookie.save();

}

static void clearTable() {

    fx::clear();
    speech.frames = 0;
    mood = Mood::Calm;
    paused = false;
    cursor = 0;
    for (Chip &chip : chips) chip.to = Chip::Nowhere;

}

static void beginBet() {

    game.clearHands();
    cursor = lastChip;
    while (cursor > 0 && !game.canBet(Amounts[cursor])) cursor--;
    setPhase(Phase::Bet);
    saveGame();

}

void newGame() {

    clearTable();
    game.begin();
    shownPurse = game.purse;
    lastChip = 0;
    setGameState(GameState::Play);
    beginBet();
    say("Welcome!", Mood::Happy);

}


// ----------------------------------------------------------------------------
//  Chips.
//
static void throwChip(uint8_t kind, Chip::To to, int16_t x, int16_t y) {

    uint8_t place = 0;
    Chip *free = nullptr;

    for (Chip &chip : chips) {
        if (chip.to == Chip::Nowhere)       free = &chip;
        else if (chip.to == Chip::Pile)     place++;
    }

    if (free == nullptr) return;                    // the pile is as big as it gets

    *free = { (int16_t)(x * 16), (int16_t)(y * 16), kind, to, place };

}

static void sendPile(Chip::To to) {

    for (Chip &chip : chips) {
        if (chip.to == Chip::Pile) chip.to = to;
    }

}

// A fifth of the way there, each frame. True: it has arrived.
static bool approach(int16_t &at, int16_t to) {

    const int16_t away = to * 16 - at;
    const int16_t step = away / 5;

    at += step ? step : away > 0 ? 1 : away < 0 ? -1 : 0;
    return away > -16 && away < 16;

}

static void updateChips() {

    for (Chip &chip : chips) {

        if (chip.to == Chip::Nowhere) continue;

        int16_t x, y;
        getChipSlot(chip, x, y);
        const bool there = approach(chip.x, x) & approach(chip.y, y);

        if (there && chip.to != Chip::Pile) {
            if (chip.to != Chip::Tray) fx::burst(fx::SPARK, x + 7, y + 7, 3, 14, Colour::Gold);
            chip.to = Chip::Nowhere;
        }

    }

}


// ----------------------------------------------------------------------------
//  Cards.
//
static void dealCard(uint8_t hand, bool up = true) {

    const uint8_t index = game.hands[hand].count;

    game.draw(hand);
    shown[hand][index] = { (Layout::ShoeX + Layout::CardWidth / 2) * 16, (Layout::ShoeY + Layout::CardHeight / 2) * 16, 0, up };
    Sound::play(Sound::Effect::Deal);

}

// They fly to their places, then turn over. True: every one has.
static bool updateCards() {

    bool settled = true;

    for (uint8_t hand = 0; hand < 3; hand++) {
        for (uint8_t i = 0; i < game.hands[hand].count; i++) {

            ShownCard &card = shown[hand][i];
            int16_t x, y;
            getCardSlot(hand, i, x, y);

            if (!(approach(card.x, x) & approach(card.y, y))) {
                settled = false;
            }
            else if (card.up && card.turn < Turned) {
                if (card.turn == 0) Sound::play(Sound::Effect::Flip);
                card.turn++;
                settled = false;
            }

        }
    }

    return settled;

}

static void turnHole() {

    game.holeUp = true;
    shown[House][0].up = true;

}

// The purse on the table counts its way to what you have.
static void updatePurse() {

    const int16_t away = game.purse - shownPurse;
    if (away == 0) return;

    const int16_t step = away / 12;
    shownPurse += step ? step : away > 0 ? 1 : -1;
    if (away > 0 && chgame.frameCount % 4 == 0) Sound::play(Sound::Effect::Tally);

}

void resumeGame() {

    clearTable();
    game = cookie.data.game;
    shownPurse = game.purse;
    setGameState(GameState::Play);

    for (uint8_t hand = 0; hand < 3; hand++) {
        for (uint8_t i = 0; i < game.hands[hand].count; i++) {
            const bool up = hand != House || i > 0 || game.holeUp;
            int16_t x, y;
            getCardSlot(hand, i, x, y);
            shown[hand][i] = { (int16_t)(x * 16), (int16_t)(y * 16), up ? Turned : (uint8_t)0, up };
        }
    }

    // The bet's chips, the biggest first.

    if (game.phase == Phase::Bet) {
        uint16_t left = game.stake;
        for (int8_t kind = 3; kind >= 0; kind--) {
            for (; left >= Amounts[kind]; left -= Amounts[kind]) throwChip(kind, Chip::Pile, 2 + kind * 17, Layout::ButtonsY);
        }
    }

    Button buttons[MaxButtons];                     // the first one that works
    getButtons(buttons);
    while (!isEnabled(buttons[cursor])) cursor++;

    say("Welcome back!", Mood::Happy);

}


// ----------------------------------------------------------------------------
//  The buttons.
//
uint8_t getButtons(Button *buttons) {

    uint8_t count = 0;

    switch (game.phase) {

        case Phase::Bet:
        case Phase::Insurance:
            for (uint8_t i = 0; i < 4; i++) buttons[count++] = static_cast<Button>(i);
            buttons[count++] = Button::Play;
            buttons[count++] = game.phase == Phase::Insurance && game.insurance == 0 ? Button::Skip : Button::Clear;
            break;

        case Phase::Play:
            buttons[count++] = Button::Hit;
            buttons[count++] = Button::Stand;
            buttons[count++] = Button::Double;
            buttons[count++] = Button::Split;
            break;

        case Phase::PeekOver:
            buttons[count++] = Button::OK;
            break;

        case Phase::HandOver:
            buttons[count++] = Button::Continue;
            buttons[count++] = Button::Quit;
            break;

        default:
            break;

    }

    return count;

}

bool isEnabled(Button button) {

    const bool insuring = game.phase == Phase::Insurance;

    switch (button) {

        case Button::Chip_1: case Button::Chip_5: case Button::Chip_10: case Button::Chip_25: {
            const uint8_t amount = Amounts[static_cast<uint8_t>(button)];
            return insuring ? game.canInsure(amount) : game.canBet(amount);
        }

        case Button::Play: case Button::Clear:  return (insuring ? game.insurance : game.stake) > 0;
        case Button::Double:                    return game.canDouble();
        case Button::Split:                     return game.canSplit();
        default:                                return true;

    }

}

// Left and right, past any that can't be used. The one pressed with A, or -1.
static int8_t updateButtons() {

    Button buttons[MaxButtons];
    const uint8_t count = getButtons(buttons);

    for (int8_t step = -1; step <= 1; step += 2) {
        if (!justPressed(step < 0 ? LEFT_BUTTON : RIGHT_BUTTON)) continue;
        for (int8_t i = cursor + step; i >= 0 && i < count; i += step) {
            if (!isEnabled(buttons[i])) continue;
            cursor = i;
            Sound::play(Sound::Effect::Click);
            break;
        }
    }

    if (frameCount < 2 || !justPressed(A_BUTTON) || !isEnabled(buttons[cursor])) return -1;
    return static_cast<int8_t>(buttons[cursor]);

}

// If the button you pressed can't be used again: a smaller chip, or else the next that can.
static void fixCursor() {

    Button buttons[MaxButtons];
    const uint8_t count = getButtons(buttons);

    for (int8_t i = cursor; i >= 0; i--) {
        if (isEnabled(buttons[i])) { cursor = i; return; }
    }

    while (cursor + 1 < count && !isEnabled(buttons[cursor])) cursor++;

}


// ----------------------------------------------------------------------------
//  From hand to hand.
//
static void beginHouse() {

    game.active = House;
    turnHole();
    setPhase(Phase::House);

}

static void beginHand() {

    cursor = 0;

    if (game.hands[game.active].isBlackjack())  setPhase(Phase::Natural);
    else                                        { setPhase(Phase::Play); saveGame(); }

}

static void nextHand() {

    if (game.active == First && game.hasSecondHand()) {
        game.active = Second;
        beginHand();
        return;
    }

    const bool lost = game.hands[First].isBust() && (!game.hasSecondHand() || game.hands[Second].isBust());

    if (!lost) { beginHouse(); return; }

    game.active = House;
    turnHole();
    setPhase(Phase::Finish);

}

static void showMoney(int16_t amount, int16_t x, int16_t y) {

    char text[8];
    if (amount > 0) fmtMoney(fmtStr(text, "+"), amount);
    else            fmtMoney(text, amount);
    fx::floatText(text, x, y, amount > 0 ? Colour::Gold : Colour::Red);

}

static void celebrate(int16_t x) {

    fx::fountain(fx::COIN, x, Layout::HandY + 12, 20);
    fx::burst(fx::STAR, x, Layout::HandY + 8, 10, 30, Colour::White);

}


// ----------------------------------------------------------------------------
//  The phases.
//
static void updateBet() {

    const int8_t pressed = updateButtons();
    if (pressed < 0) return;

    switch (static_cast<Button>(pressed)) {

        case Button::Play:
            Sound::play(Sound::Effect::Choose);
            sendPile(Chip::Bet);
            speech.frames = 0;
            game.hands[First].bet = game.stake;
            setPhase(Phase::Deal);
            break;

        case Button::Clear:
            Sound::play(Sound::Effect::Wrong);
            sendPile(Chip::Tray);
            game.clearBet();
            cursor = 0;
            break;

        default:
            Sound::play(Sound::Effect::Chip, pressed * 2);
            throwChip(pressed, Chip::Pile, getButtonX(cursor), Layout::ButtonsY);
            game.bet(Amounts[pressed]);
            lastChip = pressed;
            fixCursor();
            break;

    }

}

static void updateDeal(bool settled) {

    if (frameCount % Deal_Step == 1 && frameCount < 4 * Deal_Step) {
        const uint8_t card = frameCount / Deal_Step;
        dealCard(card & 1 ? First : House, card > 0);       // the dealer's first stays down
        return;
    }

    if (frameCount < 4 * Deal_Step || !settled) return;

    cursor = 0;

    if (!game.houseShowsAce()) { beginHand(); return; }

    // A $1 bet, or an empty purse, can't be insured.

    if (!game.canInsure(1)) { setPhase(Phase::Peek); return; }

    say("Insurance?", Mood::RaisedEye, Always);
    setPhase(Phase::Insurance);
    saveGame();

}

static void updateInsurance() {

    const int8_t pressed = updateButtons();
    if (pressed < 0) return;

    switch (static_cast<Button>(pressed)) {

        case Button::Play: case Button::Skip:
            Sound::play(Sound::Effect::Choose);
            setPhase(Phase::Peek);
            break;

        case Button::Clear:
            Sound::play(Sound::Effect::Wrong);
            game.clearInsurance();
            cursor = 0;
            break;

        default:
            Sound::play(Sound::Effect::Chip, pressed * 2);
            throwChip(pressed, Chip::Insurance, getButtonX(cursor), Layout::ButtonsY);
            game.insure(Amounts[pressed]);
            fixCursor();
            break;

    }

}

static void updatePeek() {

    if (frameCount == 1) say("Let me see..", Mood::RaisedEye, Always);
    if (frameCount < Peek_Length) return;

    cursor = 0;

    if (game.hands[House].isBlackjack()) {
        turnHole();
        setPhase(Phase::HouseBlackjack);
        return;
    }

    if (game.insurance) {
        say("No Blackjack.\nYou lose your\ninsurance.", Mood::Happy, Always);
        showMoney(-(int16_t)game.insurance, Layout::PlatesX + 4, Layout::InsuranceY);
        Sound::play(Sound::Effect::Mine);
        game.insurance = 0;
    }
    else {
        say("No Blackjack.", Mood::Sad, Always);
    }

    setPhase(Phase::PeekOver);
    saveGame();

}

static void updateHouseBlackjack(bool settled, bool skip) {

    static bool paid;

    if (frameCount == 1) paid = false;

    if (!paid) {

        if (!settled || frameCount < 12) return;

        const bool both = game.hands[First].isBlackjack();
        const int16_t won = game.settleHouseBlackjack();

        if (won > 0)            say("You have 21\nas well, and\ninsurance!", Mood::Angry, Always);
        else if (both)          say("Two Blackjacks!\nIt is a push.", Mood::RaisedEye, Always);
        else if (won == 0)      say("Blackjack!\nInsurance pays,\nhand loses.", Mood::RaisedEye, Always);
        else                    say("Dealer has\nBlackjack!", Mood::Happy, Always);

        if (won > 0)            celebrate(Layout::HandX);
        else if (won < 0)       fx::shake(10, 2);

        Sound::play(won > 0 ? Sound::Effect::Yours : won == 0 ? Sound::Effect::Push : Sound::Effect::Mine);
        if (won) showMoney(won, Layout::HandX + 10, Layout::HandY - 6);

        game.insurance = 0;
        paid = true;
        frameCount = 2;
        return;

    }

    if (frameCount >= Settle_Length || skip) setPhase(Phase::Finish);

}

static void updatePlay() {

    const int8_t pressed = updateButtons();
    if (pressed < 0) return;

    Sound::play(Sound::Effect::Choose);
    speech.frames = 0;

    switch (static_cast<Button>(pressed)) {

        case Button::Hit:
            dealCard(game.active);
            setPhase(Phase::Hit);
            break;

        case Button::Double:
            game.doubleUp();
            throwChip(1, Chip::Bet, Layout::HandX, Layout::ButtonsY);
            dealCard(game.active);
            setPhase(Phase::Hit);
            break;

        case Button::Split:
            setPhase(Phase::Split);
            break;

        default:
            nextHand();
            break;

    }

}

static void updateHit(bool settled) {

    if (!settled) return;

    const Hand &hand = game.hands[game.active];

    if (hand.isBust())          setPhase(Phase::Bust);
    else if (hand.sideways)     nextHand();
    else                        { setPhase(Phase::Play); fixCursor(); }

}

static void updateSplit(bool settled) {

    if (frameCount == 1) {
        game.split();
        shown[Second][0] = shown[First][1];
        throwChip(1, Chip::Bet, Layout::HandX, Layout::ButtonsY);
        Sound::play(Sound::Effect::Flip);
    }

    if (frameCount == 24) dealCard(First);
    if (frameCount == 24 + Deal_Step) dealCard(Second);
    if (frameCount <= 24 + Deal_Step || !settled) return;

    if (game.hands[First].sideways)     beginHouse();
    else                                beginHand();

}

static void updateNatural(bool skip) {

    if (frameCount == 1) {
        say("Blackjack!", Mood::Angry);
        fx::banner("BLACKJACK!", fx::B_RAINBOW, BannerY, Natural_Length);
        fx::fountain(fx::CONFETTI, getHandCentre(game.active), Layout::HandY + 10, 30);
        audio::led(audio::LED_PARTY);
        Sound::play(Sound::Effect::Blackjack);
    }

    if (skip || frameCount >= Natural_Length) nextHand();

}

static void updateBust(bool skip) {

    const int16_t x = getHandCentre(game.active);

    if (frameCount == 1) {
        say("You are bust!", Mood::Happy);
        fx::banner("BUST!", fx::B_RED, BannerY, 60);
        fx::shake(14, 2);
        fx::burst(fx::DUST, x, Layout::HandY + 14, 12, 34, Colour::Silver);
        showMoney(-(int16_t)game.hands[game.active].bet, x + 10, Layout::HandY - 6);
        Sound::play(Sound::Effect::Bust);
    }

    if (skip || frameCount >= Bust_Length) nextHand();

}

static void updateHouse(bool settled) {

    if (!settled || frameCount < House_Step) return;

    if (game.houseDraws()) {
        dealCard(House);
        frameCount = 0;
        return;
    }

    settling = First;
    setPhase(Phase::Settle);

}

static void settleHand(uint8_t hand) {

    const Outcome outcome = game.getOutcome(hand);
    const int16_t won = game.settle(hand);
    const int16_t x = getHandCentre(hand);

    switch (outcome) {

        case Outcome::Blackjack:
        case Outcome::Win:
            say(game.hands[House].isBust() ? "I am bust.\nYou win!" : outcome == Outcome::Win ? "You win!" : "Blackjack pays\n3 to 2!", Mood::Angry);
            fx::banner("YOU WIN!", outcome == Outcome::Win ? fx::B_GOLD : fx::B_RAINBOW, BannerY, 60);
            celebrate(x);
            Sound::play(Sound::Effect::Yours);
            break;

        case Outcome::Push:
            say("We push. You\nkeep your bet.", Mood::RaisedEye);
            fx::banner("PUSH", fx::B_GOLD, BannerY, 60);
            Sound::play(Sound::Effect::Push);
            break;

        case Outcome::Lose:
            say(game.hands[House].isBlackjack() ? "Dealer has\nBlackjack!" : "Dealer wins!", Mood::Happy);
            fx::shake(6, 1);
            Sound::play(Sound::Effect::Mine);
            break;

    }

    if (won) showMoney(won, x + 10, Layout::HandY - 6);

}

static void updateSettle(bool skip) {

    // A bust hand has lost already.

    if (frameCount == 1 && (game.hands[settling].count == 0 || game.hands[settling].isBust())) frameCount = Settle_Length;

    if (frameCount == 6) settleHand(settling);

    if (frameCount < Settle_Length && !(skip && frameCount > 30)) return;

    if (settling == Second) { setPhase(Phase::Finish); return; }

    settling = Second;
    frameCount = 0;

}

static void updateFinish(bool settled) {

    if (!settled || shownPurse != game.purse || frameCount < 20) return;

    if (game.purse >= WinningPurse || game.purse <= 0) {

        const bool won = game.purse > 0;
        clearTable();
        game.phase = Phase::None;
        saveGame();
        Sound::play(won ? Sound::Effect::Win : Sound::Effect::Lose);
        setGameState(won ? GameState::Win : GameState::Lose);
        return;

    }

    cursor = 0;
    setPhase(Phase::HandOver);
    saveGame();

}

static void leave() {

    clearTable();
    setGameState(GameState::Title);

}

static void updateHandOver() {

    const int8_t pressed = updateButtons();
    if (pressed < 0) return;

    Sound::play(Sound::Effect::Choose);

    if (static_cast<Button>(pressed) == Button::Quit) { leave(); return; }

    speech.frames = 0;
    mood = Mood::Calm;
    setPhase(Phase::Collect);

}


// ----------------------------------------------------------------------------
//  Pausing: only when the game waits for you.
//
static bool canPause() {

    return game.phase == Phase::Bet || game.phase == Phase::Insurance || game.phase == Phase::PeekOver || game.phase == Phase::Play || game.phase == Phase::HandOver;

}

static void updatePause() {

    if (justPressed(UP_BUTTON) && pauseOption > 0)      { pauseOption = 0; Sound::play(Sound::Effect::Click); }
    if (justPressed(DOWN_BUTTON) && pauseOption < 1)    { pauseOption = 1; Sound::play(Sound::Effect::Click); }

    if (justPressed(B_BUTTON) || (justPressed(A_BUTTON) && pauseOption == 0)) {
        paused = false;
        Sound::play(Sound::Effect::Click);
    }
    else if (justPressed(A_BUTTON)) {
        saveGame();
        leave();
    }

}

void play() {

    updateGlow(game.phase == Phase::Natural);

    if (paused) {
        frameCount--;                               // the phase waits
        updatePause();
        if (gameState == GameState::Play) renderPause(pauseOption);
        else                              gfx_clear(Colour::Black);
        return;
    }

    if (canPause() && frameCount > 1 && justPressed(B_BUTTON)) {
        frameCount--;
        paused = true;
        pauseOption = 0;
        Sound::play(Sound::Effect::Click);
        renderPause(pauseOption);
        return;
    }

    if (speech.frames && speech.frames != Always && --speech.frames == 0) mood = Mood::Calm;

    updateChips();
    updatePurse();

    const bool settled = updateCards();
    const bool skip = justPressed(A_BUTTON) && frameCount > 12;

    switch (game.phase) {

        case Phase::Bet:                updateBet(); break;
        case Phase::Deal:               updateDeal(settled); break;
        case Phase::Insurance:          updateInsurance(); break;
        case Phase::Peek:               updatePeek(); break;
        case Phase::HouseBlackjack:     updateHouseBlackjack(settled, skip); break;
        case Phase::Play:               updatePlay(); break;
        case Phase::Natural:            updateNatural(skip); break;
        case Phase::Hit:                updateHit(settled); break;
        case Phase::Split:              updateSplit(settled); break;
        case Phase::Bust:               updateBust(skip); break;
        case Phase::House:              updateHouse(settled); break;
        case Phase::Settle:             updateSettle(skip); break;
        case Phase::Finish:             updateFinish(settled); break;
        case Phase::HandOver:           updateHandOver(); break;

        case Phase::PeekOver:
            if (updateButtons() < 0) break;
            Sound::play(Sound::Effect::Choose);
            speech.frames = 0;
            mood = Mood::Calm;
            beginHand();
            break;

        case Phase::Collect:
            if (frameCount == 1) Sound::play(Sound::Effect::Deal);
            if (frameCount < Collect_Length) break;
            beginBet();
            say("Place your bet.", Mood::Calm);
            break;

        case Phase::None:
            break;

    }

    fx::update();
    if (gameState == GameState::Play) renderTable();
    else                              gfx_clear(Colour::Black);

}
