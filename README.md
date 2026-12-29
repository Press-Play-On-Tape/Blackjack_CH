# Blackjack for CHGame

Turn $500 into $1000 against the house: hit, stand, double, split and insure.

This is Press Play On Tape's Arduboy game, ported to CHGame. The Arduboy project is kept, unchanged, in [original/](original/). The splash screen is Regicide's.

Everything is in the program: there is no data file to copy to the SD card.

## Controls

| Button | Playing | Menus |
|---|---|---|
| LEFT / RIGHT | Choose a chip or a button | |
| UP / DOWN | | Move; scroll the rules |
| A | Press it; hurry things along | Choose |
| B | Pause | Back |
| START | Hold for 3 s to go back to the CHGame menu | Skips the splash |

The Arduboy's A or B on the title chose the dealer. Here it is DEALER on the menu, and it is remembered.

The game is saved whenever it starts to wait for you. RESUME on the title carries on from there, even after turning off.

## Art

Every picture is a PNG in [art/](art/), at the size it is drawn. Edit them with any paint program, then rebuild the image data and the game:

```
python3 scripts/make_art.py
sh scripts/build.sh
```

`make_art.py` writes `src/images/Sprites.h` and `Sprites.cpp`, plus `art/sheet.png` (every sprite, 4x) so you can check the result. Don't edit `sheet.png`: it is not read. It needs Pillow (`pip3 install pillow`).

- **Transparency:** magenta (#FF00FF) is see-through. Fully transparent pixels work too.
- **Colours:** 16, the same as German Whist's, in [art/palette/Blackjack.clr](art/palette/) for the Mac colour picker (Colour Palettes tab, menu > Open..., or copy it to `~/Library/Colors`). `Blackjack.ase` and `.gpl` are the same for other paint programs. `Blackjack_Splash.*` hold the splash's colours. Any other colour becomes the nearest of the 16.
- **Changing the colours themselves:** they are in two places that must agree, `GAME` in [scripts/palette.py](scripts/palette.py) and `Palettes::Game` in [src/utils/Palettes.h](src/utils/Palettes.h). `make_art.py` stops if they don't. Then run `python3 scripts/make_swatches.py`.
- **Buttons** are `Button_*`, with their words in the picture. They can be any width that fits: the game centres the row. The game greys the ones you can't use. `Chips` is $1, $5, $10 and $25.
- **Dealers:** the first is `Dealer`, with `Dealer_Brows`, `Dealer_Eyes` and `Dealer_Mouth` on it; the second is `Dealer_Mario`, with `Dealer_Mario_Face` on it (calm, angry, an eye raised, blinking).
- **Cards** are put together from pieces: `Card_Front`, then `Card_Ranks` (A to K), `Card_Suits_Small`, and `Card_Suits` or `Card_Faces` (J, Q, K). Draw the ranks in black: the game makes them red for the red suits.
- **The table** is `Tile_Wall`, `Wall_Sign`, `Table_Rail`, `Tile_Felt`, `Table_Print` and `Bet_Spot`. The tiles repeat: they must be 32 x 32, with nothing see-through.
- **The title and the endings** are `Title_*`, `Won_*`, `Broke_*` and `Chip_Pile`.
- **Sheets** are frames of one width, side by side. How many is in `SHEETS` in [scripts/make_art.py](scripts/make_art.py).
- **Positions** are in `Layout` in [src/utils/Constants.h](src/utils/Constants.h).

The sparks, coins, confetti, banners, light bulbs, number plates and speech bubbles (but for their tail) are drawn by the program, so they have no PNGs.

`scripts/draw_art.py` drew the PNGs that are this game's own, some from the Arduboy's. It never overwrites one already in `art/` unless you name it or pass `--force`, so your edits are safe.

## Changes from the Arduboy version

- **Colour, and the whole 128 x 128 screen**, with cards that fly and turn over, chips you throw in the ring, coins, and a sign with chasing lights.
- **New:** hand totals, rules on the title menu, pausing, saving and sound settings.
- **Sound:** the Arduboy's formula-made noise needs hardware CHGame lacks. There is a new tune, and effects.
- **A blackjack stands by itself.** You had to press STAND.

These were faults, and are fixed:

- **Insurance** now pays 2 to 1. The original showed that, but gave back too little, and nothing at all unless you had insured exactly half your bet.
- **The dealer** counted aces as 1 when choosing whether to draw, so he drew on an ace and a 9. He now stands on 17 or more.
- **A $1 bet** can't be insured, but pressing A let you.

These rules are the original's, though many casinos differ: a blackjack only ties with any other 21; an ace and a ten after a split still pays 3 to 2; and the dealer looks for a blackjack only when he shows an ace, not a ten.

## Building

Open `Blackjack_CH.ino` in the Arduino IDE with the CHGame board package, then choose board Rev0 or Rev1. Or, without the IDE:

```
sh scripts/build.sh            # both boards; or rev0 / rev1
python3 scripts/make_chgame.py # packs both into build/Blackjack_CH.chgame, for the SD card menu
```

The game uses about 45 KB of the 50.9 KB of flash and 14.4 KB of the 18.4 KB of RAM. The menu picture, `docs/cart.png`, is the title screen, made by `python3 scripts/make_cart.py` after a host test run.

## Testing on a computer

```
sh scripts/host_test/run.sh 60
```

This plays 60 whole games on a Mac, in about 20 seconds, with the CHGame library's own drawing and saving code, pressing the game's buttons: every screen, pausing and resuming. It checks every hand's result and money against the rules written out a second time. It saves a frame of each step to `scripts/host_test/shots/`.
