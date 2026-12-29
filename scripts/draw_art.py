#!/usr/bin/env python3
"""Drew the PNGs in art/ that are Blackjack's own, some from the Arduboy's
pictures (original/assets), coloured in:

    python3 scripts/draw_art.py [Name ...] [--force]

It never overwrites a PNG that is already in art/, unless you name it or pass
--force, so your own edits are safe. After it, run scripts/make_art.py.
(The cards, dealer, felt, wall, rail, corners and font came from GermanWhist_CH's
art/, and Splash_*.png from Regicide_CH's: they are not drawn here.)
"""
import random
import sys
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from make_art import FONT_CELL, FONT_ROWS, load_png  # noqa: E402
from palette import CLEAR, PAL  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"
OLD = ROOT / "original" / "assets"
_ = CLEAR
BLACK, WHITE, DARK, FELT, LIGHT, SILVER, RED, WINE, GOLD, WOOD, BLUE, NAVY, SKIN, TAN, BROWN = range(15)


def blank(w, h, c=_):
    return [[c] * w for _i in range(h)]


def paste(to, px, x, y):
    for j, row in enumerate(px):
        for i, c in enumerate(row):
            if c != _:
                to[y + j][x + i] = c


def old(name, box=None):
    """An Arduboy picture: True where it is white."""
    im = Image.open(OLD / name).convert("RGBA")
    if box:
        im = im.crop(box)
    return [[im.getpixel((x, y))[0] > 128 and im.getpixel((x, y))[3] > 128 for x in range(im.width)] for y in range(im.height)]


def outlined(px, c=BLACK):
    """The same, a pixel bigger all round, with an outline."""
    h, w = len(px), len(px[0])
    out = blank(w + 2, h + 2)
    for y in range(h):
        for x in range(w):
            if px[y][x] != _:
                for dy in (0, 1, 2):
                    for dx in (0, 1, 2):
                        out[y + dy][x + dx] = c
    paste(out, px, 1, 1)
    return out


def trimmed(bits):
    """Without its empty edges."""
    rows = [y for y, r in enumerate(bits) if any(r)]
    cols = [x for x in range(len(bits[0])) if any(r[x] for r in bits)]
    return [r[cols[0]:cols[-1] + 1] for r in bits[rows[0]:rows[-1] + 1]]


def ramped(bits, stops):
    """The white pixels in a ramp of colours, top to bottom, dithered where two meet."""
    h = len(bits)
    out = blank(len(bits[0]), h)
    for y in range(h):
        at = y * len(stops) / h
        i = int(at)
        a, b = stops[i], stops[min(i + 1, len(stops) - 1)]
        for x, on in enumerate(bits[y]):
            if on:
                out[y][x] = b if at - i > 0.7 and (x + y) & 1 else a
    return out


def lettering(name, stops, edge, box=None):
    return outlined(outlined(ramped(trimmed(old(name, box)), stops), edge))


def words(text, colour):
    """In art/Font.png's letters."""
    font = load_png(ART / "Font.png", PAL)
    fw, fh = FONT_CELL
    cols = []
    for ch in text:
        if ch == " ":
            cols += [[_] * fh] * 3
            continue
        r = next(i for i, line in enumerate(FONT_ROWS) if ch in line)
        k = FONT_ROWS[r].index(ch)
        glyph = [[font[r * fh + y][k * fw + x] != _ for y in range(fh)] for x in range(fw)]
        cols += [[colour if on else _ for on in c] for c in glyph if any(c)] + [[_] * fh]
    cols.pop()
    return [[c[y] for c in cols] for y in range(fh)]


def title_cards():
    """The jack and the ace: black inside them is ink, black around them is clear."""
    bits = trimmed(old("SplashScreen.png", (30, 34, 100, 64)))
    h, w = len(bits), len(bits[0])
    outside = set()
    todo = [(x, y) for x in range(w) for y in range(h - 1) if (x in (0, w - 1) or y == 0) and not bits[y][x]]
    while todo:
        x, y = todo.pop()
        if (x, y) in outside or not (0 <= x < w and 0 <= y < h) or bits[y][x]:
            continue
        outside.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return outlined([[_ if (x, y) in outside else WHITE if bits[y][x] else BLACK for x in range(w)] for y in range(h)])


def button(text, light, mid, dark, least=0):
    t = words(text, WHITE)
    w, h = max(len(t[0]) + 6, least), 14
    px = blank(w, h, mid)
    for y in range(h):
        for x in range(w):
            if (x in (0, w - 1)) and (y in (0, h - 1)):
                px[y][x] = _
            elif x in (0, w - 1) or y in (0, h - 1) or ((x in (1, w - 2)) and (y in (1, h - 2))):
                px[y][x] = BLACK
            elif y == 1:
                px[y][x] = light
            elif y >= h - 3:
                px[y][x] = dark
    paste(px, t, (w - len(t[0])) // 2, 3)
    return px


SMALL = {"0": ["###", "# #", "# #", "# #", "###"], "1": [" # ", "## ", " # ", " # ", "###"],
         "2": ["###", "  #", "###", "#  ", "###"], "5": ["###", "#  ", "###", "  #", "###"]}


def chip(value, colour, dark, mark):
    """15 x 15, from above, with its value."""
    n, mid = 15, 7
    px = blank(n, n)
    for y in range(n):
        for x in range(n):
            dx, dy = x - mid, y - mid
            d = dx * dx + dy * dy
            if d > 56:
                continue
            if d > 41:
                px[y][x] = BLACK
            elif d > 23:
                spoke = abs(dx) <= 1 or abs(dy) <= 1 or (abs(abs(dx) - abs(dy)) <= 1)
                px[y][x] = mark if spoke else colour
            else:
                px[y][x] = dark if d > 17 else colour
    w = len(value) * 4 - 1
    for i, ch in enumerate(value):
        for y, row in enumerate(SMALL[ch]):
            for x, on in enumerate(row):
                if on == "#":
                    px[5 + y][mid - w // 2 + i * 4 + x] = mark
    return px


def chips():
    frames = [chip("1", SILVER, WHITE, BLACK), chip("5", RED, WINE, WHITE), chip("10", BLUE, NAVY, WHITE), chip("25", LIGHT, DARK, WHITE)]
    return [sum((f[y] for f in frames), []) for y in range(15)]


def brows():
    """Over the dealer's own, 21 x 5: calm, angry, one raised."""
    out = blank(63, 5, SKIN)
    lines = {
        0: ["", "", "", "    EEEE     EEEE    ", "   EEEEEE   EEEEEE   "],
        1: ["", "   EE           EE   ", "   EEEE       EEEE   ", "     EEEE   EEEE     ", "       EE   EE       "],
        2: ["", "             EEEE    ", "            EEEEEE   ", "    EEEE             ", "   EEEEEE            "],
    }
    for f, rows in lines.items():
        for y, row in enumerate(rows):
            for x, on in enumerate(row):
                if on == "E":
                    out[y][f * 21 + x] = BROWN
    return out


def mario_face():
    out = blank(96, 24)
    for f, name in enumerate(["Normal", "Angry", "RaisedEye", "Blink"]):
        bits = old(f"dealer/Dealer_Mario_{name}.png")
        for y in range(24):
            for x in range(24):
                side = min(x, 23 - x)
                if bits[y][x]:
                    c = WHITE if f < 3 and 7 <= y <= 10 and 6 <= side <= 9 else TAN if 11 <= y <= 16 and side >= 9 else SKIN
                elif y >= 21:
                    c = WINE if y == 21 else TAN
                elif y >= 12:
                    c = BLACK
                else:
                    c = TAN if side <= 5 and y >= 3 else BROWN if y <= 6 else BLACK
                out[y][f * 24 + x] = c
    return out


def table_print():
    """Printed on the felt, curving."""
    px = blank(66, 26)
    for text, top, bend in (("BLACKJACK", 1, 5), ("PAYS 3 TO 2", 12, 5)):
        x, w = 0, len(words(text, LIGHT)[0])
        for ch in text:                                 # each letter whole, lower in the middle
            if ch == " ":
                x += 3
                continue
            t = words(ch, LIGHT)
            at = (x + len(t[0]) / 2 - w / 2) / 33
            paste(px, t, 33 - w // 2 + x, top + round(bend * (1 - at * at)))
            x += len(t[0]) + 1
    return px


def bet_spot():
    """The ring your chips go in."""
    w, h = 80, 36
    px = blank(w, h)
    for y in range(h):
        for x in range(w):
            d = ((x - 39.5) / 40) ** 2 + ((y - 17.5) / 18) ** 2
            if 0.88 < d <= 1 or 0.74 < d <= 0.79:
                px[y][x] = LIGHT
            elif d <= 0.74:
                px[y][x] = DARK
    t = words("BET", LIGHT)
    paste(px, t, 40 - len(t[0]) // 2, 14)
    return px


def wall_sign():
    """Behind the dealer. The game puts the light bulbs round it."""
    w, h = 68, 29
    px = blank(w, h, BLACK)
    for x in range(w):
        for y in range(h):
            if x in (0, w - 1) or y in (0, h - 1):
                px[y][x] = _ if x in (0, w - 1) and y in (0, h - 1) else WOOD
            elif x in (4, w - 5) and 4 <= y <= h - 5 or y in (4, h - 5) and 4 <= x <= w - 5:
                px[y][x] = WINE
    for text, colour, y in (("Blackjack", GOLD, 6), ("WIN $1000", WHITE, 15)):
        t = words(text, colour)
        paste(px, t, (w - len(t[0])) // 2, y)
    return px


def chip_pile():
    """The bank's chips, side on, along the bottom of the winner's screen."""
    rnd = random.Random(21)
    w, h = 128, 26
    px = blank(w, h)
    heights = [5, 3, 6, 2, 4, 3, 5, 2, 4, 6]
    for i, n in enumerate(heights):
        x0 = i * 13 - 1
        for k in range(n):
            colour, dark = rnd.choice([(SILVER, WHITE), (RED, WINE), (BLUE, NAVY), (LIGHT, DARK), (GOLD, WOOD)])
            x1, y1 = x0 + rnd.randint(-1, 1), h - 4 - k * 4
            for y in range(4):
                for x in range(13):
                    if not 0 <= x1 + x < w:
                        continue
                    edge = y == 0 or x in (0, 12)
                    px[y1 + y][x1 + x] = BLACK if edge else dark if y == 3 else WHITE if x % 4 == 2 and colour != SILVER else BLACK if x % 4 == 2 else colour
            if k == n - 1:
                for x in range(1, 12):
                    if 0 <= x1 + x < w and y1 > 1:
                        px[y1 - 1][x1 + x] = BLACK
                        px[y1][x1 + x] = colour
    return px


GOLDEN = [WHITE, GOLD, GOLD, WOOD]
PICTURES = {
    "Title_Cards": title_cards,
    "Title_Logo": lambda: lettering("SplashScreen.png", GOLDEN, BROWN, (0, 0, 128, 28)),
    "Won_1": lambda: lettering("YouWon_01.png", GOLDEN, BROWN),
    "Won_2": lambda: lettering("YouWon_02.png", GOLDEN, BROWN),
    "Broke_1": lambda: lettering("YouAreBroke_01.png", [WHITE, SILVER, BLUE], NAVY),
    "Broke_2": lambda: lettering("YouAreBroke_02.png", [WHITE, SILVER, BLUE], NAVY),
    "Button_Hit": lambda: button("HIT", WHITE, BLUE, NAVY, 24),
    "Button_Stand": lambda: button("STAND", TAN, RED, WINE),
    "Button_Double": lambda: button("DOUBLE", GOLD, WOOD, BROWN),
    "Button_Split": lambda: button("SPLIT", BLUE, NAVY, BLACK),
    "Button_Play": lambda: button("PLAY", WHITE, LIGHT, DARK),
    "Button_Clear": lambda: button("CLEAR", RED, WINE, BROWN),
    "Button_Skip": lambda: button("SKIP", RED, WINE, BROWN, 30),
    "Button_OK": lambda: button("OK", WHITE, LIGHT, DARK, 30),
    "Button_Continue": lambda: button("CONTINUE", WHITE, LIGHT, DARK),
    "Button_Quit": lambda: button("QUIT", RED, WINE, BROWN),
    "Chips": chips,
    "Chip_Pile": chip_pile,
    "Dealer_Brows": brows,
    "Dealer_Mario_Face": mario_face,
    "Table_Print": table_print,
    "Bet_Spot": bet_spot,
    "Wall_Sign": wall_sign,
}


def main():
    names = [a for a in sys.argv[1:] if not a.startswith("--")]
    force = "--force" in sys.argv
    if any(n not in PICTURES for n in names):
        sys.exit("it draws: " + ", ".join(PICTURES))
    for name, draw in PICTURES.items():
        path = ART / f"{name}.png"
        if (names and name not in names) or (path.exists() and not (force or names)):
            continue
        px = draw()
        im = Image.new("P", (len(px[0]), len(px)))
        im.putpalette([v for c in PAL for v in c])
        im.putdata([c for r in px for c in r])
        im.save(path)
        print(f"art/{name}.png  {im.width} x {im.height}")


if __name__ == "__main__":
    main()
