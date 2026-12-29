#pragma once

#include <stdint.h>

#include "../utils/Constants.h"
#include "../utils/Enums.h"

// A card is 0 ... 51: a suit (hearts, diamonds, spades, clubs) of thirteen, ace to king.
static inline uint8_t cardSuit(uint8_t card)        { return card / 13; }
static inline uint8_t cardRank(uint8_t card)        { return card % 13; }           // 0: the ace

struct Hand {

    uint8_t count;
    uint8_t cards[Constants::MaxCards];
    bool sideways;                      // the last card: doubled, or a split ace
    uint16_t bet;

    uint8_t getHard() const;                        // aces are 1
    uint8_t getValue() const;                       // the best: an ace is 11 if it can be
    bool isBust() const                             { return this->getHard() > 21; }
    bool isBlackjack() const;

};

// The rules and the money: no pictures and no timing.
struct Game {

    Phase phase;
    uint8_t active;                     // the hand being played
    bool holeUp;                        // the dealer's first card is showing
    int16_t purse;
    uint16_t stake;                     // your first bet
    uint16_t insurance;
    Hand hands[3];
    uint8_t used[7];                    // a bit for each card that has left the deck

    void begin();
    void clearHands();
    uint8_t draw(uint8_t hand);

    bool hasSecondHand() const                      { return this->hands[Constants::Second].count > 0; }
    uint16_t getTotalBet() const;

    bool canBet(uint8_t amount) const;
    bool canInsure(uint8_t amount) const;
    bool canDouble() const;
    bool canSplit() const;

    void bet(uint8_t amount);
    void clearBet();
    void insure(uint8_t amount);
    void clearInsurance();
    void doubleUp();                                // (the money: then draw a card)
    void split();                                   // (the same: then draw one for each hand)

    bool houseShowsAce() const                      { return cardRank(this->hands[Constants::House].cards[1]) == 0; }
    bool houseDraws() const                         { return this->hands[Constants::House].getValue() < 17; }

    Outcome getOutcome(uint8_t hand) const;
    int16_t settle(uint8_t hand);                   // pays you: what you won, or lost (-)
    int16_t settleHouseBlackjack();                 // the same, with the insurance

};
