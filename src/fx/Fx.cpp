#pragma GCC optimize("Os")
#include "Fx.h"
#include <chgame/Mask.h>

// The banner's letters, with their corners rounded: each corner pixel that sticks out
// goes, all round a letter (but not where two of its squares only just touch).
static void maskRounded35(Mask &m, int x, int y, const char *text, uint8_t scale, const int8_t *dy) {

    constexpr uint8_t MaxStride = 17;                   // (128 + 2 pixels, and to spare)

    maskText35(m, x, y, text, scale, dy);
    if (scale < 3 || m.stride > MaxStride) return;      // too thin to lose any

    uint8_t above[MaxStride] = {}, row[MaxStride];      // as they were, before any went

    for (uint8_t r = 0; r < m.h + 2; r++) {

        uint8_t *bits = m.bits + r * m.stride;
        const bool last = r == m.h + 1;
        for (uint8_t i = 0; i < m.stride; i++) row[i] = bits[i];

        for (uint8_t i = 0; i < m.stride; i++) {

            // Each row, and the same a pixel to the left and to the right.

            const auto left  = [i](const uint8_t *b)            { return (uint8_t)(b[i] >> 1 | (i ? b[i - 1] << 7 : 0)); };
            const auto right = [i, &m](const uint8_t *b)        { return (uint8_t)(b[i] << 1 | (i + 1 < m.stride ? b[i + 1] >> 7 : 0)); };
            const uint8_t *below = bits + m.stride;

            const uint8_t u = above[i], d = last ? 0 : below[i], l = left(row), r_ = right(row);
            const uint8_t ul = left(above), ur = right(above), dl = last ? 0 : left(below), dr = last ? 0 : right(below);

            const uint8_t corner = (~u & ~l & ~ul & d & r_) | (~u & ~r_ & ~ur & d & l) | (~d & ~l & ~dl & u & r_) | (~d & ~r_ & ~dr & u & l);
            bits[i] = row[i] & ~corner;

        }

        for (uint8_t i = 0; i < m.stride; i++) above[i] = row[i];

    }

}

#define maskText35 maskRounded35
#include <chgame/Sizzle.inl>
#undef maskText35

#include "../utils/Palettes.h"

void updateGlow(bool rainbow) {

    static const uint16_t Rainbow[12] = {
        0xF22, 0xF82, 0xFE2, 0x8F2, 0x2F4, 0x2FC, 0x2EF, 0x28F, 0x62F, 0xA2F, 0xF2E, 0xF28,
    };
    static const uint16_t Golden[8] = { 0xE91, 0xFA2, 0xFC3, 0xFD5, 0xFE8, 0xFEA, 0xFFC, 0xFFF };

    static uint8_t t = 0;
    t++;

    const uint8_t wave = (t >> 2) & 15;
    pal::setFx(Colour::Glow, rainbow ? Rainbow[(t >> 2) % 12] : Golden[wave < 8 ? wave : 15 - wave]);

}
