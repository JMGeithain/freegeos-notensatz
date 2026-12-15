#!/usr/bin/env python3
"""Erzeugt Notensatz/ntool.goh: Bild-Moniker (15 x 15, 16 Farben mit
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
COL = {'X': 0, 'W': 15, 'G': 8, 'R': 4}
RGB = {0: (0, 0, 0), 15: (255, 255, 255), 8: (85, 85, 85), 4: (170, 0, 0)}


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

with open(os.path.join(here, '..', 'Notensatz', 'ntool.goh'), 'w') as f:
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
print('ntool.goh und werkzeuge.png geschrieben')
