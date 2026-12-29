#pragma once

#include <stdint.h>

// The cards' random numbers (the library's fx::rnd() is for show, from a fixed seed).
void seedRandom(uint32_t value);
uint8_t randomTo(uint8_t max);                      // 0 ... max - 1
