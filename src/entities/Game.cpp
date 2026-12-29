#include "Game.h"
#include "../utils/Random.h"

using namespace Constants;


uint8_t Hand::getHard() const {

    uint8_t total = 0;

    for (uint8_t i = 0; i < this->count; i++) {
        const uint8_t rank = cardRank(this->cards[i]);
        total += rank >= 9 ? 10 : rank + 1;
    }

    return total;

}

uint8_t Hand::getValue() const {

    const uint8_t total = this->getHard();

    if (total < 12) {
        for (uint8_t i = 0; i < this->count; i++) {
            if (cardRank(this->cards[i]) == 0) return total + 10;
        }
    }

    return total;

}

bool Hand::isBlackjack() const {

    return this->count == 2 && this->getValue() == 21;

}


void Game::begin() {

    *this = Game();
    this->purse = StartingPurse;
    this->phase = Phase::Bet;

}

void Game::clearHands() {

    for (Hand &hand : this->hands) hand = Hand();
    for (uint8_t &bits : this->used) bits = 0;

    this->active = First;
    this->holeUp = false;
    this->stake = 0;
    this->insurance = 0;

}

uint8_t Game::draw(uint8_t hand) {

    uint8_t card;

    do {
        card = randomTo(52);
    } while (this->used[card / 8] & (1 << (card % 8)));

    this->used[card / 8] |= 1 << (card % 8);
    this->hands[hand].cards[this->hands[hand].count++] = card;
    return card;

}

uint16_t Game::getTotalBet() const {

    // Until the cards are dealt, there is only the stake.

    const uint16_t bets = this->hands[First].bet + this->hands[Second].bet;
    return bets ? bets : this->stake;

}


// ----------------------------------------------------------------------------
//  The money.
//
bool Game::canBet(uint8_t amount) const {

    return this->stake + amount <= MaxBet && this->purse >= amount;

}

bool Game::canInsure(uint8_t amount) const {

    return this->insurance + amount <= this->stake / 2 && this->purse >= amount;

}

bool Game::canDouble() const {

    const Hand &hand = this->hands[this->active];
    return hand.count == 2 && !hand.isBlackjack() && this->purse >= (int16_t)this->stake;

}

bool Game::canSplit() const {

    const Hand &hand = this->hands[First];
    return this->active == First && !this->hasSecondHand() && hand.count == 2
        && cardRank(hand.cards[0]) == cardRank(hand.cards[1]) && this->purse >= (int16_t)this->stake;

}

void Game::bet(uint8_t amount) {

    this->stake += amount;
    this->purse -= amount;

}

void Game::clearBet() {

    this->purse += this->stake;
    this->stake = 0;

}

void Game::insure(uint8_t amount) {

    this->insurance += amount;
    this->purse -= amount;

}

void Game::clearInsurance() {

    this->purse += this->insurance;
    this->insurance = 0;

}

void Game::doubleUp() {

    Hand &hand = this->hands[this->active];
    hand.bet += this->stake;
    hand.sideways = true;
    this->purse -= this->stake;

}

void Game::split() {

    Hand &first = this->hands[First], &second = this->hands[Second];

    second.cards[0] = first.cards[1];
    second.count = first.count = 1;
    second.bet = this->stake;
    this->purse -= this->stake;

    // Split aces have one card each, and that is all.

    if (cardRank(first.cards[0]) == 0) first.sideways = second.sideways = true;

}


// ----------------------------------------------------------------------------
//  Who won. Equal is a push, however each made it (the Arduboy's rule).
//
Outcome Game::getOutcome(uint8_t index) const {

    const Hand &hand = this->hands[index], &house = this->hands[House];

    if (hand.isBust()) return Outcome::Lose;

    const uint8_t yours = hand.getValue(), his = house.getValue();

    if (his > 21 || yours > his)    return hand.isBlackjack() ? Outcome::Blackjack : Outcome::Win;
    if (yours == his)               return Outcome::Push;
    return Outcome::Lose;

}

int16_t Game::settle(uint8_t index) {

    const int16_t bet = this->hands[index].bet;
    int16_t won = 0;

    switch (this->getOutcome(index)) {
        case Outcome::Lose:         return -bet;
        case Outcome::Push:         break;
        case Outcome::Win:          won = bet; break;
        case Outcome::Blackjack:    won = bet * 3 / 2; break;
    }

    this->purse += bet + won;
    return won;

}

int16_t Game::settleHouseBlackjack() {

    // Insurance pays 2 to 1, and comes back with it.

    const int16_t insured = this->insurance * 2;
    this->purse += insured + this->insurance;

    return insured + this->settle(First);

}
