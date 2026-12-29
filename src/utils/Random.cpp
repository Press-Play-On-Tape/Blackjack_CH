#include "Random.h"

static uint32_t seed = 0x2545F491;

void seedRandom(uint32_t value) {

    seed ^= value;
    if (seed == 0) seed = 1;            // xorshift would stick at 0

}

uint8_t randomTo(uint8_t max) {

    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return (seed >> 8) % max;

}
