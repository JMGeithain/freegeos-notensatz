#!/usr/bin/env python3
"""Programmsymbol von Notensatz: ein Notenblatt (weiss, mit Eselsohr)
mit fuenf Notenlinien, zwei durch einen Balken verbundenen Achteln und
einer Viertelnote; ein blauer Cursorstrich. In den 16 GEOS-Farben,
auf durchsichtigem Grund.

Erzeugt Notensatz/nicon.goh (gross 64x40, normal 48x30, klein 32x20,
Werkzeug 15x15 - alle 4 Bit mit Maske), icon/notensatz-64x40.pcx zum
Nachbearbeiten im Icon-Editor und icon/vorschau.png.
Aufruf:  python3 make_icon.py"""
import os
from PIL import Image

here = os.path.dirname(os.path.abspath(__file__))
GEOS = [(0,0,0),(0,0,170),(0,170,0),(0,170,170),(170,0,0),(170,0,170),(170,85,0),
        (170,170,170),(85,85,85),(85,85,255),(85,255,85),(85,255,255),(255,85,85),
        (255,85,255),(255,255,85),(255,255,255)]
T = -1
BLACK, BLUE, LGRAY, DGRAY, LBLUE, WHITE = 0, 1, 7, 8, 9, 15


def rect(img, x0, y0, x1, y1, c):
    for y in range(max(0, y0), min(len(img), y1)):
        for x in range(max(0, x0), min(len(img[0]), x1)):
            img[y][x] = c


def head(img, cx, cy, big):
    """Notenkopf: schraeges Oval aus Pixeln"""
    if big:
        pts = [(-1, -1), (0, -1), (1, -1), (-2, 0), (-1, 0), (0, 0), (1, 0),
               (-2, 1), (-1, 1), (0, 1), (1, 1), (-1, 2), (0, 2)]
    else:
        pts = [(0, -1), (1, -1), (-1, 0), (0, 0), (1, 0), (-1, 1), (0, 1)]
    for dx, dy in pts:
        img[cy + dy][cx + dx] = BLACK


def icon(W, H, w, h):
    img = [[T] * W for _ in range(H)]
    x0, y0 = (W - w) // 2, (H - h) // 2
    x1, y1 = x0 + w, y0 + h
    ear = max(2, h // 5)
    # Blatt mit Rand und Eselsohr oben rechts
    rect(img, x0, y0, x1, y1, WHITE)
    for x in range(x0, x1):
        img[y0][x] = DGRAY
        img[y1 - 1][x] = DGRAY
    for y in range(y0, y1):
        img[y][x0] = DGRAY
        img[y][x1 - 1] = DGRAY
    for i in range(ear):
        for x in range(x1 - ear + i, x1):
            img[y0 + i][x] = T
        img[y0 + i][x1 - ear + i] = DGRAY
        if i < ear - 1:
            img[y0 + ear - 1][x1 - ear + i] = DGRAY
    if h < 16:
        # Werkzeugsymbol: drei Linien, eine Note
        for k in range(3):
            y = y0 + 3 + 3 * k
            for x in range(x0 + 2, x1 - 2):
                img[y][x] = DGRAY
        head(img, x0 + 6, y0 + 9, False)
        rect(img, x0 + 7, y0 + 3, x0 + 8, y0 + 9, BLACK)
        rect(img, x0 + 7, y0 + 3, x0 + 10, y0 + 4, BLACK)
        return img
    big = h >= 28
    gap = 4 if big else 3 if h >= 20 else 2
    top = y0 + ear + (2 if big else 1)
    lx0, lx1 = x0 + 3, x1 - 3
    for k in range(5):
        y = top + k * gap
        for x in range(lx0, lx1):
            img[y][x] = DGRAY
    # Taktstrich am Ende
    rect(img, lx1 - 1, top, lx1, top + 4 * gap + 1, BLACK)
    # zwei Achtel mit Balken, eine Viertel
    hx = [lx0 + (lx1 - lx0) * f // 100 for f in (24, 46, 72)]
    hy = [top + 3 * gap, top + 2 * gap + gap // 2, top + 2 * gap]
    stem_top = top - (2 if big else 1)
    for i, (cx, cy) in enumerate(zip(hx, hy)):
        head(img, cx, cy, big)
        sx = cx + (1 if big else 1)
        st = stem_top if i < 2 else hy[2] - (3 * gap if big else 3 * gap)
        rect(img, sx + (1 if big else 0), max(st, y0 + 1), sx + (2 if big else 1), cy, BLACK)
    bt = 2 if big else 1
    rect(img, hx[0] + (2 if big else 1), stem_top, hx[1] + (3 if big else 2), stem_top + bt, BLACK)
    # blauer Cursor vor der Viertel
    cx = hx[2] - (5 if big else 3)
    rect(img, cx, top - gap // 2, cx + (2 if big else 1), top + 4 * gap + gap // 2 + 1, LBLUE)
    return img


SIZES = [
    ('NLargeIconMoniker', 'large', 'icon', 64, 40, 46, 38),
    ('NSmallIconMoniker', 'standard', 'icon', 48, 30, 36, 29),
    ('NTinyIconMoniker', 'tiny', 'icon', 32, 20, 24, 20),
    ('NMiniIconMoniker', 'tiny', 'tool', 15, 15, 13, 15),
]


def bitmap(img):
    W = len(img[0])
    out = []
    for row in img:
        for x in range(0, W, 8):
            b = 0
            for k in range(8):
                if x + k < W and row[x + k] != T:
                    b |= 0x80 >> k
            out.append(b)
        for x in range(0, W, 2):
            a = max(row[x], 0)
            b = max(row[x + 1], 0) if x + 1 < W else 0
            out.append((a << 4) | b)
    return out


def fmt(d):
    return ',\n'.join('\t\t' + ', '.join('0x%02x' % v for v in d[i:i + 16])
                      for i in range(0, len(d), 16))


def to_image(img, bg):
    W, H = len(img[0]), len(img)
    im = Image.new('RGB', (W, H), bg)
    for y in range(H):
        for x in range(W):
            if img[y][x] != T:
                im.putpixel((x, y), GEOS[img[y][x]])
    return im


parts = ['/* Erzeugt von tools/make_icon.py - Notensatz-Symbol (Notenblatt, durchsichtig) */\n\n']
imgs = []
for name, size, style, W, H, w, h in SIZES:
    img = icon(W, H, w, h)
    imgs.append(img)
    d = bitmap(img)
    parts.append('@visMoniker %s = {\n    size = %s;\n    style = %s;\n    aspectRatio = normal;\n'
                 '    color = color4;\n    cachedSize = %d, %d;\n    gstring {\n'
                 '\tGSDrawBitmapAtCP(%d),\n\tBitmap(%d, %d, BMC_UNCOMPACTED, (BMF_4BIT | BMT_MASK)),\n'
                 '%s,\n\tGSEndString()\n    }\n}\n\n' % (name, size, style, W, H, len(d) + 6, W, H, fmt(d)))
with open(os.path.join(here, '..', 'Notensatz', 'nicon.goh'), 'w') as f:
    f.write(''.join(parts))

pal = Image.new('P', (64, 40))
flat = []
for c in GEOS:
    flat += list(c)
pal.putpalette(flat + [0] * (768 - len(flat)))
pal.putdata([LGRAY if v == T else v for row in imgs[0] for v in row])
pal.save(os.path.join(here, '..', 'icon', 'notensatz-64x40.pcx'))

row = []
for bg in ((255, 255, 255), (170, 170, 170)):
    ims = [to_image(i, bg).resize((len(i[0]) * 4, len(i) * 4), Image.NEAREST) for i in imgs]
    w = sum(i.width for i in ims) + 20 * len(ims)
    canvas = Image.new('RGB', (w, 170), bg)
    x = 10
    for i in ims:
        canvas.paste(i, (x, 5))
        x += i.width + 20
    row.append(canvas)
prev = Image.new('RGB', (row[0].width, 340))
prev.paste(row[0], (0, 0))
prev.paste(row[1], (0, 170))
prev.save(os.path.join(here, '..', 'icon', 'vorschau.png'))
print('nicon.goh, notensatz-64x40.pcx und vorschau.png geschrieben')
