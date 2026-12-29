// Plays Blackjack on this computer (not the board): see run.sh. The game and the
// CHGame library's drawing, particles, palette and saving are the real ones; only
// CHGfx (the screen), the buttons and the sound are stand-ins.
//
// An autopilot presses the buttons. Every frame it checks the game against rules
// written out again here, and it stops on any undefined behaviour, drawing outside
// the screen, or a card found twice or a dollar lost.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <set>
#include <string>
#include <vector>
#include "src/Blackjack.h"
#include "CHGfx_internal.h"

uint32_t hostMicros = 0;
constexpr int FB = GFX_FB_STRIDE * GFX_H, GUARD = 4096, SCRATCH = 1024;
static uint8_t screen[GUARD + FB + GUARD] __attribute__((aligned(4)));
uint8_t * const gfx_fb = screen + GUARD;
uint16_t gfx_pal[16];
GfxClip gfx__clip = { 0, 0, GFX_W, GFX_H };
static uint32_t frames = 0;

static void fail(const std::string &what) { fprintf(stderr, "FAILED at frame %u: %s\n", frames, what.c_str()); exit(1); }
#define expect(ok, what) do { if (!(ok)) fail(what); } while (0)

// --- the screen ------------------------------------------------------------------------

void gfx_setPalette(const uint16_t *p, int n) { memcpy(gfx_pal, p, n * 2); }
void gfx_pixel(int x, int y, uint8_t c) {
    expect(c < 16, "a colour over 15");
    if (x < gfx__clip.x0 || y < gfx__clip.y0 || x >= gfx__clip.x1 || y >= gfx__clip.y1) return;
    uint8_t &b = gfx_fb[y * GFX_FB_STRIDE + x / 2];
    b = (x & 1) ? (b & 0x0F) | (c << 4) : (b & 0xF0) | c;
}
void gfx_clear(uint8_t c) { memset(gfx_fb, c * 17, FB); }
void gfx_fillRect(int x, int y, int w, int h, uint8_t c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) gfx_pixel(x + i, y + j, c); }
void gfx_hline(int x, int y, int w, uint8_t c) { gfx_fillRect(x, y, w, 1, c); }
void gfx_vline(int x, int y, int h, uint8_t c) { gfx_fillRect(x, y, 1, h, c); }
void gfx_rect(int x, int y, int w, int h, uint8_t c) { gfx_hline(x, y, w, c); gfx_hline(x, y + h - 1, w, c); gfx_vline(x, y, h, c); gfx_vline(x + w - 1, y, h, c); }
void gfx_line(int, int, int, int, uint8_t) { fail("gfx_line"); }
void gfx_scroll(int, int, int, int, int) { fail("gfx_scroll"); }
void gfx_resetClip() { gfx__clip = { 0, 0, GFX_W, GFX_H }; }
void gfx_setClip(int x, int y, int w, int h) {
    auto in = [](int v) { return (int16_t)(v < 0 ? 0 : v > 128 ? 128 : v); };
    gfx__clip = { in(x), in(y), in(x + w), in(y + h) };
}
static uint8_t scratch[SCRATCH + GUARD] __attribute__((aligned(4)));
uint8_t *gfx_chunkScratch() { return scratch; }
static void checkGuards() {
    static const uint8_t zero[GUARD] = {};
    expect(!memcmp(screen, zero, GUARD) && !memcmp(screen + GUARD + FB, zero, GUARD), "drew outside the screen's memory");
    expect(!memcmp(scratch + SCRATCH, zero, GUARD), "ran past the 1 KB scratch");
}

static int shotCount = 0;
static bool picturing = true;                                         // the first part only
static void shot(const std::string &name) {
    static std::set<std::string> taken;
    if (!picturing || !taken.insert(name).second) return;
    shotCount++;
    FILE *f = fopen(("shots/" + name + ".ppm").c_str(), "wb");
    expect(f, "shots/ is missing");
    fprintf(f, "P6 128 128 255\n");
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
        uint8_t b = gfx_fb[y * GFX_FB_STRIDE + x / 2];
        uint16_t c = gfx_pal[(x & 1) ? b >> 4 : b & 15];
        uint8_t rgb[3] = { (uint8_t)((c >> 12) * 17), (uint8_t)((c >> 7 & 15) * 17), (uint8_t)((c >> 1 & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

// --- the buttons -------------------------------------------------------------------------

static uint8_t nextButtons = 0;
uint8_t chgame_readButtons() { return nextButtons; }

// --- the rules, written out again ----------------------------------------------------------

static Game before;
static int gamesToPlay = 0;
static uint32_t phaseSeen = 0;
static long games = 0, handsPlayed = 0, wins = 0, losses = 0, splits = 0, splitAces = 0, doubles = 0, insured = 0, houseBJ = 0, naturals = 0, busts = 0, pushes = 0, evens = 0;
static int startPurse = 0, insurance = 0, most = 0;

static int hard(const Hand &h) { int t = 0; for (int i = 0; i < h.count; i++) t += std::min(h.cards[i] % 13 + 1, 10); return t; }
static int best(const Hand &h) { int t = hard(h); for (int i = 0; i < h.count; i++) if (h.cards[i] % 13 == 0 && t <= 11) return t + 10; return t; }
static bool natural(const Hand &h) { return h.count == 2 && best(h) == 21; }

// What a finished hand should have made, insurance and all.
static int expectedNet() {
    int net = 0; const Hand &house = game.hands[2];
    for (int i = 0; i < 2; i++) {
        const Hand &h = game.hands[i]; if (!h.count) continue;
        if (hard(h) > 21) net -= h.bet;
        else if (best(house) > 21 || best(h) > best(house)) net += natural(h) ? h.bet * 3 / 2 : h.bet;
        else if (best(h) < best(house)) net -= h.bet;
        else pushes++;
    }
    if (insurance) { insured++; net += natural(house) && house.cards[1] % 13 == 0 ? 2 * insurance : -insurance; }
    return net;
}

static void checkTable() {
    bool seen[52] = {};
    for (auto &h : game.hands) { expect(h.count <= 12, "too many cards"); most = std::max(most, (int)h.count); for (int i = 0; i < h.count; i++) { expect(h.cards[i] < 52 && !seen[h.cards[i]], "a card twice"); seen[h.cards[i]] = true; } }
    expect(game.purse >= 0, "a purse below nothing");
    expect(game.stake <= 200 && game.insurance <= game.stake / 2, "too big a bet");
    Button b[MaxButtons]; int n = getButtons(b);
    if (n) { expect(cursor < n && isEnabled(b[cursor]), "a button chosen that can't be used"); for (int i = 0; i < n; i++) { int x = getButtonX(i); expect(x >= 0 && x < 128, "a button off the screen"); } }

    Phase from = before.phase, to = game.phase;
    if (from == to) return;
    if (to == Phase::Deal) { startPurse = game.purse + game.stake; insurance = 0; expect(game.stake > 0, "no bet"); handsPlayed++; }
    if (to == Phase::Peek) insurance = game.insurance;
    if (to == Phase::HouseBlackjack) { houseBJ++; expect(natural(game.hands[2]), "no blackjack"); }
    if (from == Phase::Peek && to == Phase::PeekOver) expect(!natural(game.hands[2]), "he had a blackjack");
    if (to == Phase::Natural) { naturals++; expect(natural(game.hands[game.active]), "not a blackjack"); }
    if (to == Phase::Bust) { busts++; expect(hard(game.hands[game.active]) > 21, "not bust"); }
    if (from == Phase::Hit && to == Phase::Play) expect(hard(game.hands[game.active]) <= 21, "bust, and playing on");
    if (from == Phase::House && to == Phase::Settle) {
        Hand h = game.hands[2]; expect(best(h) >= 17, "the dealer stopped too soon");
        if (h.count > 2) { h.count--; expect(best(h) < 17, "the dealer drew too many"); }
    }
    if (to == Phase::Finish) {
        int net = expectedNet(); if (!net) evens++;
        expect(game.purse == startPurse + net, "the money: " + std::to_string(startPurse) + " then " + std::to_string(game.purse) + ", not " + std::to_string(startPurse + net));
        for (int i = 0; i < 2; i++) if (i == 0 || game.hands[1].count) expect(game.hands[i].bet == game.stake || game.hands[i].bet == 2 * game.stake, "the hand's bet");
    }
    if (to == Phase::HandOver) expect(game.purse > 0 && game.purse < 1000 && shownPurse == game.purse, "it should be over");
}

// Two cards are on their way to a new hand: the place for the first doesn't change when the second comes.
static void checkLanded() {
    static bool dealt[3][12] = {}; static int16_t was[3][12][2]; static Phase phase = Phase::None;
    const bool dealing = game.phase == Phase::Deal || (game.phase == Phase::Split && frameCount > 1);
    for (int h = 0; h < 3; h++) for (int i = 0; i < 12; i++) {
        const bool here = dealing && i < game.hands[h].count;
        if (here) {
            int16_t x, y; getCardSlot(h, i, x, y);
            if (phase == game.phase && dealt[h][i]) expect(x == was[h][i][0] && y == was[h][i][1], "a card moved for the next one");
            was[h][i][0] = x; was[h][i][1] = y;
        }
        dealt[h][i] = here;
    }
    phase = game.phase;
}

// --- a frame -------------------------------------------------------------------------------

static void frame(uint8_t buttons) {
    before = game; GameState state = gameState; frames++; expect(frames < 400000u * (gamesToPlay + 1), "it never ends"); hostMicros += 16667 + rand() % 7; nextButtons = buttons;
    chgame.frameCount++; chgame.pollButtons();
    pal::tick(); audio::update(); cookie.flush();
    memset(scratch, 0xA5, SCRATCH);                              // nothing may be left there
    game_Loop();
    expect(gfx__clip.x1 == 128 && gfx__clip.y1 == 128 && !gfx__clip.x0 && !gfx__clip.y0, "the clip was left on");
    checkGuards();
    pal::commit();
    if (speech.frames) for (const char *c = speech.text; *c; c++) expect(*c == ' ' || *c == '\n' || Images::Font[*c - '!'][0], "a letter the font lacks");
    if (speech.frames) {                                          // a bubble: it fits, left of the dealer's face
        std::string line, text = std::string(speech.text) + "\n"; int lines = 0;
        for (char c : text) if (c == '\n') { lines++; expect(textWidth(line.c_str()) + 8 <= 84 && line.size() <= 20, "a bubble too wide: " + line); line.clear(); } else line += c;
        expect(lines <= 3, "a bubble too tall");
    }
    if (gameState == GameState::Play && state == GameState::Play) { phaseSeen |= 1u << (int)game.phase; checkTable(); checkLanded(); }
}
static void press(uint8_t b) { frame(b); frame(0); }
static void idle(int n) { while (n--) frame(0); }

// --- the autopilot -----------------------------------------------------------------------------

static bool shooting = false;
static int style = 0, target = 0;                                 // 0: any button; 1: sensible; 2: big bets

static uint8_t goTo(Button want) {
    Button b[MaxButtons]; int n = getButtons(b), at = -1;
    for (int i = 0; i < n; i++) if (b[i] == want) at = i;
    if (at < 0 || !isEnabled(want)) return 255;
    return cursor < at ? RIGHT_BUTTON : cursor > at ? LEFT_BUTTON : A_BUTTON;
}

static uint8_t pilot() {
    static bool down = false; down = !down; if (!down) return 0;
    if (shooting && frameCount < 40) return 0;
    Button b[MaxButtons]; int n = getButtons(b); uint8_t go;
    if (!n) return !shooting && rand() % 12 == 0 ? A_BUTTON : 0;
    if (game.phase == Phase::HandOver) return goTo(Button::Continue);
    if (style == 0 && rand() % 3) { int r = rand() % 5; return r < 2 ? RIGHT_BUTTON : r < 4 ? LEFT_BUTTON : A_BUTTON; }
    switch (game.phase) {
        case Phase::Bet:
            if (game.stake == 0) target = style == 2 ? 200 : 1 + rand() % 120;
            for (auto [c, v] : { std::pair{ Button::Chip_25, 25 }, { Button::Chip_10, 10 }, { Button::Chip_5, 5 }, { Button::Chip_1, 1 } })
                if (game.stake + v <= target && (go = goTo(c)) != 255) return go;
            return goTo(Button::Play);
        case Phase::Insurance:
            if (rand() % 3 && (go = goTo(Button::Chip_10)) != 255) return go;
            if ((go = goTo(Button::Skip)) != 255) return go;
            return goTo(Button::Play);
        case Phase::Play: {
            if ((go = goTo(Button::Split)) != 255 && (style || rand() % 2)) return go;
            int v = best(game.hands[game.active]);
            if (v >= 9 && v <= 11 && (go = goTo(Button::Double)) != 255) return go;
            return goTo(v < 17 ? Button::Hit : Button::Stand);
        }
        default: return A_BUTTON;
    }
}

static const char *Phases[] = { "none", "bet", "deal", "insurance", "peek", "peekover", "housebj", "play", "natural", "hit", "split", "bust", "house", "settle", "finish", "handover", "collect" };

static void takeShots() {
    if (!shooting || gameState != GameState::Play) return;
    int f = frameCount; std::string t = Phases[(int)game.phase];
    if (game.hasSecondHand()) t += game.hands[0].sideways && game.hands[1].sideways ? "_two_sideways" : "_two";
    else if (game.hands[0].sideways) t += "_double";
    if (game.phase == Phase::Settle) t += "_" + std::to_string((int)game.getOutcome(settling));
    if (game.hands[0].count > 5) t += "_many"; if (game.hands[2].count > 4) t += "_house_many";
    if (f == 8 || f == 26 || f == 39 || f == 70) shot(t + "_" + std::to_string(f));
    if (game.phase == Phase::Bet && game.stake > 60) shot("bet_pile");
}

static void wholeGame() {
    int still = 0;
    while (gameState == GameState::Play) {
        Phase from = game.phase; frame(pilot()); takeShots();
        if (game.phase == Phase::Split && from != Phase::Split) { splits++; if (game.hands[0].cards[0] % 13 == 0) splitAces++; }
        if (from == Phase::Play && game.phase == Phase::Hit && game.hands[game.active].sideways) doubles++;
        still = game.phase == from ? still + 1 : 0; expect(still < 5000, "stuck in " + std::string(Phases[(int)game.phase]));
    }
    expect(gameState == GameState::Win || gameState == GameState::Lose, "a strange end");
    bool won = gameState == GameState::Win; (won ? wins : losses)++; games++;
    expect(won ? game.purse >= 1000 : game.purse == 0, "ended too soon");
    for (int i = 0; i < 200; i++) { frame(0); if (i % 40 == 20) shot(std::string(won ? "win_" : "lose_") + std::to_string(i)); }
    idle(2); expect(cookie.data.game.phase == Phase::None, "a finished game can't be resumed");
    press(A_BUTTON); expect(gameState == GameState::Title, "back to the title");
}

// A hand set up card by card, to check the money that chance seldom does.
static Hand cards(std::initializer_list<int> c, int bet) { Hand h = Hand(); for (int x : c) h.cards[h.count++] = x; h.bet = bet; return h; }
static void money() {
    auto play = [](Hand you, Hand house, int ins) { Game g = Game(); g.purse = 500 - you.bet - ins; g.stake = you.bet; g.insurance = ins; g.hands[0] = you; g.hands[2] = house; int net = ins ? g.settleHouseBlackjack() : g.settle(0); expect(g.purse == 500 + net, "a net that isn't"); return net; };
    expect(play(cards({ 0, 12 }, 10), cards({ 9, 8 }, 0), 0) == 15, "blackjack pays 3 to 2");
    expect(play(cards({ 9, 12 }, 10), cards({ 25, 8 }, 0), 0) == 10, "a win");
    expect(play(cards({ 9, 8 }, 10), cards({ 22, 21 }, 0), 0) == 0, "a push");
    expect(play(cards({ 9, 8 }, 10), cards({ 11, 13 }, 0), 5) == 0, "full insurance is even");
    expect(play(cards({ 9, 8 }, 10), cards({ 11, 13 }, 0), 2) == -6, "part insurance");
    expect(play(cards({ 0, 9 }, 10), cards({ 11, 13 }, 0), 5) == 10, "insured, and both have blackjack");
    Game g = Game(); g.hands[2] = cards({ 0, 5 }, 0); expect(!g.houseDraws(), "stands on a soft 17");
    g.hands[2] = cards({ 0, 4 }, 0); expect(g.houseDraws(), "draws on a soft 16");
}

int main(int argc, char **argv) {
    int n = argc > 1 ? atoi(argv[1]) : 4; int part = argc > 2 ? atoi(argv[2]) : 1;
    gamesToPlay = n; srand(part); picturing = part == 1; money(); expect(textWidth("$") > 3 - 1 && Images::Font['$' - '!'][0], "no dollar sign");

    pal::init(Palettes::Splash); pal::setCycling(false); game_Setup();

    // The splash, then the title with no game to resume.
    for (int i = 0; i < 48; i++) { frame(0); if (i % 12 == 6) shot("splash_" + std::to_string(i / 12)); }
    press(A_BUTTON); expect(gameState == GameState::Title, "the title");
    seedRandom(part * 7919);
    for (int i = 0; i < 260; i++) { frame(0); if (i == 8 || i == 30 || i == 50 || i == 70) shot("title_in_" + std::to_string(i)); if (i == 150) shot("title"); }

    // The other dealer, and back.
    press(DOWN_BUTTON); press(A_BUTTON); idle(3); expect(cookie.data.mario, "the other dealer"); idle(40); shot("title_dealer");
    if (part % 2) press(A_BUTTON);

    // Sound settings are saved.
    press(DOWN_BUTTON); press(A_BUTTON); idle(4); shot("title_sound");
    press(A_BUTTON); press(DOWN_BUTTON); press(A_BUTTON); idle(4);
    cookie.load(); expect(!cookie.data.music && !cookie.data.sfx, "sound off, saved");
    press(A_BUTTON); press(UP_BUTTON); press(A_BUTTON); press(B_BUTTON); expect(cookie.data.music && cookie.data.sfx, "sound on");

    // The rules, top to bottom.
    for (int i = 0; i < 3; i++) press(DOWN_BUTTON);
    press(A_BUTTON); expect(gameState == GameState::Instructions, "the rules");
    for (int i = 0; i < 480; i++) { frame(DOWN_BUTTON); if (i % 100 == 40 || i == 479) shot("rules_" + std::to_string(i)); }
    press(B_BUTTON); expect(gameState == GameState::Title, "back from the rules");
    idle(5);

    // A game: pause and leave it wherever it waits; each time it comes back the same.
    shooting = part == 1; style = 1; press(A_BUTTON); expect(gameState == GameState::Play, "a new game");
    std::set<int> todo = { (int)Phase::Bet, (int)Phase::Insurance, (int)Phase::PeekOver, (int)Phase::Play, (int)Phase::HandOver };
    while (!todo.empty()) {
        if (gameState != GameState::Play) { idle(80); press(A_BUTTON); expect(gameState == GameState::Title, "the title"); games++; expect(++gamesToPlay < n + 40, "a phase never met"); press(A_BUTTON); continue; }
        if (!todo.count((int)game.phase) || (game.phase == Phase::Bet && !game.stake)) { frame(pilot()); takeShots(); continue; }
        if (frameCount < 14) { frame(0); takeShots(); continue; }
        Phase at = game.phase; todo.erase((int)at); frame(0);
        press(B_BUTTON); idle(3); shot("pause_" + std::string(Phases[(int)at]));
        press(B_BUTTON); expect(gameState == GameState::Play && game.phase == at, "unpaused");
        Game had = game; press(B_BUTTON); press(DOWN_BUTTON); press(A_BUTTON); expect(gameState == GameState::Title, "left the game");
        idle(3); game = Game(); bool m = cookie.data.mario; cookie = Cookie(); cookie.load();     // turned off and on again
        expect(cookie.data.mario == m, "the dealer is saved");
        idle(60); shot("title_resume"); press(A_BUTTON);
        expect(gameState == GameState::Play && !memcmp(&had, &game, sizeof had), "the game came back different");
        idle(30); shot("resumed_" + std::string(Phases[(int)at]));
    }
    wholeGame();

    for (int g = 1; g < n; g++) { shooting = part == 1 && g < 7; style = g % 3; idle(20); press(A_BUTTON); expect(gameState == GameState::Play, "another game"); wholeGame(); }

    expect(phaseSeen == (1u << 17) - 2, "a phase never seen");
    printf("%ld games (%ld won, %ld lost), %ld hands: %ld blackjacks, %ld splits (%ld aces), %ld doubles, %ld bust, %ld insured, %ld dealer blackjacks caught, %ld pushes, %ld even. Most cards %d. %u frames, %d shots. Save %zu of %d bytes\n",
           games, wins, losses, handsPlayed, naturals, splits, splitAces, doubles, busts, insured, houseBJ, pushes, evens, most, frames, shotCount, sizeof(Cookie::Data), save::MAX_DATA);
}
