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
]
COL = {'X': 0, 'W': 15, 'G': 8}
RGB = {0: (0, 0, 0), 15: (255, 255, 255), 8: (85, 85, 85)}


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
with open(os.path.join(here, '..', 'Notensatz', 'ntool.goh'), 'w') as f:
    f.write(''.join(parts))

im = Image.new('RGB', (3 * 15 * 6 + 40, 15 * 6 + 20), (170, 170, 170))
for i, (name, rows) in enumerate(TOOLS):
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c != '.':
                for dy in range(6):
                    for dx in range(6):
                        im.putpixel((10 + i * (15 * 6 + 10) + x * 6 + dx, 10 + y * 6 + dy), RGB[COL[c]])
im.save(os.path.join(here, '..', 'icon', 'werkzeuge.png'))
print('ntool.goh und werkzeuge.png geschrieben')
