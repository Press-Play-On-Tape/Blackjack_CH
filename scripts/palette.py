"""Blackjack's colours: the one place they are defined for the scripts.

GAME is a card table: green felt, a wooden rail. Each colour
is exact in RGB444, the 12-bit colour the CHGame screen shows (every channel a
multiple of 17), so a colour picked from the swatches (art/palette/Blackjack.clr)
is the colour on the screen.

15 is "clear" in the PNGs: the sprites never draw it. (The game itself draws
its glowing outlines in 15, whose colour it changes all the time.)

If you change GAME, change Palettes::Game in src/utils/Palettes.h to match,
then run:

    python3 scripts/make_art.py         (the sprites)
    python3 scripts/make_swatches.py    (the swatch files)
"""

# (name, (r, g, b)), by palette index.
GAME = [
    ("black",       (0x00, 0x00, 0x00)),    #  0
    ("white",       (0xFF, 0xFF, 0xFF)),    #  1
    ("felt dark",   (0x00, 0x44, 0x22)),    #  2
    ("felt",        (0x00, 0x55, 0x33)),    #  3
    ("felt light",  (0x22, 0x88, 0x55)),    #  4
    ("silver",      (0xBB, 0xBB, 0xCC)),    #  5
    ("red",         (0xEE, 0x22, 0x22)),    #  6
    ("wine",        (0x88, 0x11, 0x22)),    #  7
    ("gold",        (0xFF, 0xCC, 0x22)),    #  8
    ("wood",        (0xBB, 0x66, 0x22)),    #  9
    ("blue",        (0x33, 0x99, 0xFF)),    # 10
    ("navy",        (0x11, 0x33, 0x88)),    # 11
    ("skin",        (0xFF, 0xBB, 0x88)),    # 12
    ("tan",         (0xDD, 0x88, 0x55)),    # 13
    ("brown",       (0x55, 0x22, 0x11)),    # 14
    ("clear",       (0xFF, 0x00, 0xFF)),    # 15
]

# The splash screen's own colours (Press Play On Tape's splash, Regicide's),
# loaded while it shows: Palettes::Splash.
SPLASH = [
    ("black",       (0, 0, 0)),
    ("white",       (255, 255, 255)),
    ("blue",        (0, 0, 255)),
    ("light blue",  (37, 155, 255)),
    ("red",         (251, 0, 61)),
    ("orange",      (253, 146, 9)),
    ("yellow",      (255, 255, 10)),
    ("dark green",  (15, 119, 64)),
] + [("", (0, 0, 0))] * 7 + [("clear", (255, 0, 255))]

PAL = [c for _, c in GAME]
SPLASH_PAL = [c for _, c in SPLASH]

CLEAR = 15
