#!/usr/bin/env python3
"""Erzeugt Notensatz/Art/ntool.goh: Bild-Moniker (15 x 15, 16 Farben mit
Maske) fuer die Werkzeuge der Bedienleiste - Zeiger, Noten setzen,
Text - wie die Werkzeugkiste in GeoDraw. Dazu icon/werkzeuge.png zur
Ansicht.  X = schwarz, W = weiss, G = dunkelgrau, . = durchsichtig"""
import os
from PIL import Image

here = os.path.dirname(os.path.abspath(__file__))

TOOLS = [
    ('NToolPtrMoniker', [       # Mauszeiger
        'X..............',
        'XX.............',
        'XWX............',
        'XWWX...........',
        'XWWWX..........',
        'XWWWWX.........',
        'XWWWWWX........',
        'XWWWWWWX.......',
        'XWWWWWWWX......',
        'XWWWWWXXXX.....',
        'XWWXWWX........',
        'XWX.XWWX.......',
        'XX..XWWX.......',
        'X....XWWX......',
        '.....XXX.......',
    ]),
    ('NToolNoteMoniker', [      # Achtelnote
        '.........X.....',
        '.........XX....',
        '.........XXX...',
        '.........X.XX..',
        '.........X..XX.',
        '.........X...X.',
        '.........X...X.',
        '.........X..X..',
        '.........X.....',
        '......XXXX.....',
        '....XXXXXX.....',
        '...XXXXXXX.....',
        '...XXXXXX......',
        '....XXXX.......',
        '...............',
    ]),
    ('NToolTextMoniker', [      # "A" mit Grundlinie
        '.......X.......',
        '......XXX......',
        '......XXX......',
        '.....XX.XX.....',
        '.....XX.XX.....',
        '....XX...XX....',
        '....XX...XX....',
        '...XXXXXXXXX...',
        '...XX.....XX...',
        '..XX.......XX..',
        '..XX.......XX..',
        '.XXXX.....XXXX.',
        '...............',
        'GGGGGGGGGGGGGGG',
        '...............',
    ]),
    ('NToolLineMoniker', [      # Linie
        '...............',
        '.............X.',
        '............XX.',
        '...........XX..',
        '..........XX...',
        '.........XX....',
        '........XX.....',
        '.......XX......',
        '......XX.......',
        '.....XX........',
        '....XX.........',
        '...XX..........',
        '..XX...........',
        '.XX............',
        '...............',
    ]),
    ('NToolArrowMoniker', [     # Pfeil
        '...............',
        '.........XXXXX.',
        '..........XXXX.',
        '...........XXX.',
        '..........XXXX.',
        '.........XX.XX.',
        '........XX...X.',
        '.......XX......',
        '......XX.......',
        '.....XX........',
        '....XX.........',
        '...XX..........',
        '..XX...........',
        '.XX............',
        '...............',
    ]),
    ('NToolRectMoniker', [      # Rechteck
        '...............',
        '...............',
        'XXXXXXXXXXXXXXX',
        'X.............X',
        'X.............X',
        'X.............X',
        'X.............X',
        'X.............X',
        'X.............X',
        'X.............X',
        'X.............X',
        'X.............X',
        'XXXXXXXXXXXXXXX',
        '...............',
        '...............',
    ]),
    ('NToolRRectMoniker', [     # abgerundetes Rechteck
        '...............',
        '...............',
        '...XXXXXXXXX...',
        '.XX.........XX.',
        'X.............X',
        'X.............X',
        'X.............X',
        'X.............X',
        'X.............X',
        'X.............X',
        'X.............X',
        '.XX.........XX.',
        '...XXXXXXXXX...',
        '...............',
        '...............',
    ]),
    ('NToolEllipseMoniker', [   # Ellipse
        '...............',
        '...............',
        '.....XXXXX.....',
        '...XX.....XX...',
        '..X.........X..',
        '.X...........X.',
        'X.............X',
        'X.............X',
        'X.............X',
        '.X...........X.',
        '..X.........X..',
        '...XX.....XX...',
        '.....XXXXX.....',
        '...............',
        '...............',
    ]),
    ('NToolPolyMoniker', [      # Vieleck
        '...............',
        '......X........',
        '.....X.XX......',
        '....X....XX....',
        '...X.......XX..',
        '..X..........X.',
        '.X...........X.',
        'X...........X..',
        '.X.........X...',
        '..X.......X....',
        '...X.....X.....',
        '....X...X......',
        '.....XXX.......',
        '...............',
        '...............',
    ]),
    ('NToolFrameMoniker', [     # Textrahmen: T im gestrichelten Rahmen
        'X.X.X.X.X.X.X.X',
        '...............',
        'X.............X',
        '...XXXXXXXXX...',
        'X..XX..X..XX..X',
        '.......X.......',
        'X......X......X',
        '.......X.......',
        'X......X......X',
        '.......X.......',
        'X.....XXX.....X',
        '...............',
        'X.............X',
        '...............',
        'X.X.X.X.X.X.X.X',
    ]),
]
COL = {'X': 0, 'W': 15, 'G': 8, 'R': 4, 'Q': 2}
RGB = {0: (0, 0, 0), 15: (255, 255, 255), 8: (85, 85, 85), 4: (170, 0, 0), 2: (0, 170, 0)}


# ---- Noten, Zeichen, Abspielen (gezeichnet statt gemalt) ----
def blank():
    return [['.'] * 15 for _ in range(15)]

def rows(g):
    return [''.join(r) for r in g]

FILLED = {10: range(6, 10), 11: range(4, 11), 12: range(3, 11), 13: range(3, 10), 14: range(4, 8)}
HOLE = {11: range(7, 9), 12: range(5, 9), 13: range(5, 7)}

def note(filled=True, flags=0, dx=0):
    g = blank()
    for y, xs in FILLED.items():
        for x in xs:
            if filled or x not in HOLE.get(y, ()):
                g[y][x + dx] = 'X'
    for y in range(0, 12):
        g[y][10 + dx] = 'X'
    for i in range(flags):
        y0 = i * 3
        for (x, y) in ((11, y0), (12, y0 + 1), (13, y0 + 2), (13, y0 + 3), (11, y0 + 1)):
            if x + dx < 15:
                g[y][x + dx] = 'X'
    return g

def whole():
    g = blank()
    ov = {4: range(5, 10), 5: range(3, 12), 6: range(2, 13), 7: range(1, 14),
          8: range(2, 13), 9: range(3, 12), 10: range(5, 10)}
    hole = {5: range(5, 8), 6: range(4, 9), 7: range(4, 10), 8: range(6, 11), 9: range(7, 10)}
    for y, xs in ov.items():
        for x in xs:
            if x not in hole.get(y, ()):
                g[y][x] = 'X'
    return g

def dotted():
    g = note(True, 0, -3)
    for y in (11, 12):
        for x in (11, 12):
            g[y][x] = 'X'
    return g

def sharp():
    g = blank()
    for y in range(1, 14):
        g[y][5] = g[y][9] = 'X'
    for x in range(2, 13):
        g[5 - (x - 2) // 6][x] = g[6 - (x - 2) // 6][x] = 'X'
        g[10 - (x - 2) // 6][x] = g[11 - (x - 2) // 6][x] = 'X'
    return g

def flat():
    g = blank()
    for y in range(0, 14):
        g[y][4] = g[y][5] = 'X'
    for (x, y) in ((6, 7), (7, 7), (8, 7), (9, 8), (10, 8), (9, 9), (10, 9), (9, 10), (8, 11), (7, 12), (6, 12), (6, 13)):
        g[y][x] = 'X'
    return g

def natural():
    g = blank()
    for y in range(0, 11):
        g[y][4] = 'X'
    for y in range(4, 15):
        g[y][10] = 'X'
    for x in range(4, 11):
        g[5][x] = g[6][x] = 'X'
        g[9][x] = g[10][x] = 'X'
    return g

def tie():
    g = blank()
    for (x, y) in ((1, 9), (2, 8), (3, 7), (4, 6), (5, 6), (6, 5), (7, 5), (8, 5), (9, 6), (10, 6), (11, 7), (12, 8), (13, 9),
                   (2, 9), (3, 8), (4, 7), (5, 7), (6, 6), (7, 6), (8, 6), (9, 7), (10, 7), (11, 8), (12, 9)):
        g[y][x] = 'X'
    for (x0) in (0, 10):
        for y, xs in {11: range(1, 4), 12: range(0, 5), 13: range(1, 4)}.items():
            for x in xs:
                g[y][x + x0] = 'X'
    return g

REST = ['......X........',
        '......XX.......',
        '.......XX......',
        '.......XXX.....',
        '......XXX......',
        '.....XXX.......',
        '.....XX........',
        '......XX.......',
        '.......XX......',
        '......XXX......',
        '.....XX........',
        '....XX.........',
        '....XXX........',
        '.....XXX.......',
        '...............']

def play():
    g = blank()
    for y in range(1, 14):
        w = (6 - abs(y - 7)) * 3 // 2 + 1
        for x in range(3, 4 + w):
            g[y][x] = 'Q'
    # Rand: gruene Punkte neben Leerem werden schwarz
    def empty(x, y):
        return not (0 <= x < 15 and 0 <= y < 15) or g[y][x] == '.'
    edge = [(x, y) for y in range(15) for x in range(15) if g[y][x] == 'Q' and
            (empty(x - 1, y) or empty(x + 1, y) or empty(x, y - 1) or empty(x, y + 1))]
    for x, y in edge:
        g[y][x] = 'X'
    return g

def stop():
    g = blank()
    for y in range(2, 13):
        for x in range(2, 13):
            g[y][x] = 'X' if y in (2, 12) or x in (2, 12) else 'R'
    return g

TOOLS += [
    ('NToolDu1Moniker', rows(whole())),
    ('NToolDu2Moniker', rows(note(False))),
    ('NToolDu4Moniker', rows(note(True))),
    ('NToolDu8Moniker', rows(note(True, 1))),
    ('NToolDu16Moniker', rows(note(True, 2))),
    ('NToolDu32Moniker', rows(note(True, 3))),
    ('NToolDotMoniker', rows(dotted())),
    ('NToolSharpMoniker', rows(sharp())),
    ('NToolFlatMoniker', rows(flat())),
    ('NToolNatMoniker', rows(natural())),
    ('NToolTieMoniker', rows(tie())),
    ('NToolRestMoniker', REST),
    ('NToolPlayMoniker', rows(play())),
    ('NToolStopMoniker', rows(stop())),
]


def bitmap(rows):
    out = []
    for row in rows:
        W = len(row)
        for x in range(0, W, 8):
            b = 0
            for k in range(8):
                if x + k < W and row[x + k] != '.':
                    b |= 0x80 >> k
            out.append(b)
        for x in range(0, W, 2):
            a = COL.get(row[x], 0)
            b = COL.get(row[x + 1], 0) if x + 1 < W else 0
            out.append((a << 4) | b)
    return out


def fmt(d):
    return ',\n'.join('\t\t' + ', '.join('0x%02x' % v for v in d[i:i + 16])
                      for i in range(0, len(d), 16))


parts = ['/* Erzeugt von tools/make_tools.py - Werkzeuge der Bedienleiste */\n\n']
for name, rows in TOOLS:
    assert len(rows) == 15 and all(len(r) == 15 for r in rows), name
    d = bitmap(rows)
    parts.append('@visMoniker %s = {\n    size = tiny;\n    style = tool;\n    aspectRatio = normal;\n'
                 '    color = color4;\n    cachedSize = 15, 15;\n    gstring {\n'
                 '\tGSDrawBitmapAtCP(%d),\n\tBitmap(15, 15, BMC_UNCOMPACTED, (BMF_4BIT | BMT_MASK)),\n'
                 '%s,\n\tGSEndString()\n    }\n}\n\n' % (name, len(d) + 6, fmt(d)))
# Farbfelder fuer die Farb-Listen: 16 GEOS-Farben und "keine"
for c in range(16):
    d = []
    for y in range(15):
        row = 'X' * 15 if y in (0, 14) else 'X' + 'C' * 13 + 'X'
        for x in range(0, 15, 8):
            b = 0
            for k in range(8):
                if x + k < 15:
                    b |= 0x80 >> k
            d.append(b)
        for x in range(0, 15, 2):
            def v(ch):
                return 0 if ch == 'X' else c
            a = v(row[x]); bb = v(row[x + 1]) if x + 1 < 15 else 0
            d.append((a << 4) | bb)
    parts.append('@visMoniker NCol%dMoniker = {\n    size = tiny;\n    style = tool;\n    aspectRatio = normal;\n'
                 '    color = color4;\n    cachedSize = 15, 15;\n    gstring {\n'
                 '\tGSDrawBitmapAtCP(%d),\n\tBitmap(15, 15, BMC_UNCOMPACTED, (BMF_4BIT | BMT_MASK)),\n'
                 '%s,\n\tGSEndString()\n    }\n}\n\n' % (c, len(d) + 6, fmt(d)))
none = ['XXXXXXXXXXXXXXX'] + ['X' + ''.join('R' if (x == y or x == 12 - y) else 'W' for x in range(13)) + 'X' for y in range(13)] + ['XXXXXXXXXXXXXXX']
COL['R'] = 4
parts.append('@visMoniker NColNoneMoniker = {\n    size = tiny;\n    style = tool;\n    aspectRatio = normal;\n'
             '    color = color4;\n    cachedSize = 15, 15;\n    gstring {\n'
             '\tGSDrawBitmapAtCP(%d),\n\tBitmap(15, 15, BMC_UNCOMPACTED, (BMF_4BIT | BMT_MASK)),\n'
             '%s,\n\tGSEndString()\n    }\n}\n\n' % (len(bitmap(none)) + 6, fmt(bitmap(none))))



# ---- Bildknoepfe der Grafikleiste wie in GeoDraw (27 x 18, schwarzweiss) ----
# LineWidth/LineStyle: Bitmuster aus Library/GrObj/Art/mkrLineAttr.ui
GROBJ_WIDTH = [0x00000000, 0x00000000, 0x00000000, 0x7fe10000, 0x00038000, 0x0001c000,
               0x7fe0e000, 0x7fe07000, 0x7fe03800, 0x00001c00, 0x00000e00, 0x7fe00700,
               0x7fe00380, 0x7fe001c0, 0x7fe00080, 0x7fe00000, 0x00000000, 0x00000000]
GROBJ_STYLE = [0x00000000, 0x00000000, 0x00000000, 0x7fe10000, 0x00038000, 0x0001c000,
               0x0000e000, 0x79e07000, 0x00003800, 0x00001c00, 0x00000e00, 0x49200700,
               0x00000380, 0x000001c0, 0x00000080, 0x64e00000, 0x00000000, 0x00000000]

def mono_rows(words):
    return [''.join('X' if (w >> (31 - x)) & 1 else '.' for x in range(27)) for w in words]

def arrow_icon():
    g = [['.'] * 27 for _ in range(18)]
    # Strich wie in den GeoDraw-Symbolen, mit Spitze oben rechts
    for k in range(11):
        x, y = 8 + k, 14 - k
        g[y][x] = g[y][x + 1] = 'X'
    for (x, y) in ((20, 3), (19, 3), (18, 3), (17, 3), (16, 3), (20, 4), (20, 5), (20, 6), (20, 7),
                   (19, 4), (18, 4), (17, 4), (19, 5), (18, 5), (19, 6)):
        g[y][x] = 'X'
    # links: Strich ohne / mit Spitze (wie die Balken bei Staerke/Art)
    for x in range(1, 6):
        g[4][x] = 'X'
        g[13][x] = 'X'
    g[12][5] = g[14][5] = g[11][4] = g[15][4] = 'X'
    return [''.join(r) for r in g]

MONO = [('NLineWidthMoniker', mono_rows(GROBJ_WIDTH)),
        ('NLineStyleMoniker', mono_rows(GROBJ_STYLE)),
        ('NArrowMoniker', arrow_icon())]

for name, rows in MONO:
    d = []
    for row in rows:
        for x in range(0, 27, 8):
            b = 0
            for k in range(8):
                if x + k < 27 and row[x + k] == 'X':
                    b |= 0x80 >> k
            d.append(b)
    parts.append('@visMoniker %s = {\n    size = standard;\n    style = icon;\n    aspectRatio = normal;\n'
                 '    color = gray1;\n    cachedSize = 27, 18;\n    gstring {\n'
                 '\tGSFillBitmapAtCP(%d),\n\tBitmap(27, 18, BMC_UNCOMPACTED, BMF_MONO),\n'
                 '%s,\n\tGSEndString()\n    }\n}\n\n' % (name, len(d) + 6, fmt(d)))

with open(os.path.join(here, '..', 'Notensatz', 'Art', 'ntool.goh'), 'w') as f:
    f.write(''.join(parts))

im = Image.new('RGB', (len(TOOLS) * (15 * 6 + 10) + 10, 15 * 6 + 20), (170, 170, 170))
for i, (name, rows) in enumerate(TOOLS):
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c != '.':
                for dy in range(6):
                    for dx in range(6):
                        im.putpixel((10 + i * (15 * 6 + 10) + x * 6 + dx, 10 + y * 6 + dy), RGB[COL[c]])
im.save(os.path.join(here, '..', 'icon', 'werkzeuge.png'))
im2 = Image.new('RGB', (len(MONO) * (27 * 6 + 10) + 10, 18 * 6 + 20), (170, 170, 170))
for i, (name, rows) in enumerate(MONO):
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c == 'X':
                for dy in range(6):
                    for dx in range(6):
                        im2.putpixel((10 + i * (27 * 6 + 10) + x * 6 + dx, 10 + y * 6 + dy), (0, 0, 0))
im2.save(os.path.join(here, '..', 'icon', 'grafikleiste.png'))
print('ntool.goh und werkzeuge.png geschrieben')
