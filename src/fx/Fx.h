#pragma once

// The particles, banners and floating words are CHGame's (chgame/Sizzle.h), set up
// here. Their colours are the game's palette by CHGame's names for the same places.

#include <CHGame.h>

#define SIZZLE_CONFIGURED 1
#define SIZZLE_POOL 80
#define SIZZLE_KIND_COIN 1
#define SIZZLE_COIN_FLOOR 124
#define SIZZLE_HUES { RED, GOLD, SKIN, BLUE, WHITE }
#define SIZZLE_HUES_EXPORT 0
#define SIZZLE_CONFETTI_COLOURS { RED, GOLD, FELT_LT, BLUE, WHITE, SKIN }
#define SIZZLE_STYLES (SIZZLE_RAINBOW | SIZZLE_GOLD | SIZZLE_RED)
#define SIZZLE_FLOAT_CHARS 7
#define SIZZLE_FLOAT_CLAMP 1
#define SIZZLE_HOLD_BANNER 0

#include <chgame/Sizzle.h>

// Colour 15, Colour::Glow: once a frame. Golden, or all the colours in turn.
void updateGlow(bool rainbow);
