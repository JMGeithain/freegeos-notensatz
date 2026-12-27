#!/usr/bin/env python3
"""Programm- und Dokumentsymbol von Notensatz, in den 16 GEOS-Farben
auf durchsichtigem Grund.

Programmsymbol: ein Notenblatt (weiss, mit Eselsohr) mit fuenf
Notenlinien, zwei durch einen Balken verbundenen Achteln und einer
Viertelnote; ein blauer Cursorstrich.

Dokumentsymbol: dasselbe Motiv, aber etwas kleiner auf dem vorderen
Blatt, und dahinter drei weitere Seiten Papier, nach oben rechts
versetzt - aehnlich dem Dokument-Symbol von GeoWrite. So lassen sich
Partitur-Dateien im GeoManager vom Programm unterscheiden.

Erzeugt Notensatz/Art/nicon.goh (Programm gross 64x40, normal 48x30,
klein 32x20, Werkzeug 15x15; Dokument gross 64x40, normal 48x30,
klein 32x20 und Mini 15x15 fuer die Listenansicht des GeoManagers -
alle 4 Bit mit Maske), icon/notensatz-64x40.pcx zum Nachbearbeiten
im Icon-Editor, icon/vorschau.png (Programm),
icon/dokument-vorschau.png (Dokument) und
icon/dokument-mini-vorschau.png (Mini, neben dem Programm-Mini).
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


def doc_head(img, cx, cy, big):
    """Notenkopf des Dokumentsymbols: schraeges Oval aus Pixeln.

    Bewusst eine eigene Punktliste statt head() zu aendern, damit das
    Programmsymbol Pixel fuer Pixel unveraendert bleibt."""
    if big:
        pts = [(-1, -1), (0, -1), (1, -1), (-2, 0), (-1, 0), (0, 0),
               (1, 0), (-2, 1), (-1, 1), (0, 1), (-1, 2), (0, 2)]
    else:
        pts = [(0, -1), (1, -1), (-1, 0), (0, 0), (1, 0), (-1, 1), (0, 1)]
    for dx, dy in pts:
        if 0 <= cy + dy < len(img) and 0 <= cx + dx < len(img[0]):
            img[cy + dy][cx + dx] = BLACK


def doc_page(img, x, y, w, h, ear):
    """Ein Blatt Papier: weiss, grauer Rand, auf Wunsch Eselsohr.

    Nur das vordere Blatt bekommt ein Eselsohr (ear > 0); die drei
    Seiten dahinter bleiben einfache Rechtecke, von denen man ohnehin
    nur den oberen und den rechten Rand sieht."""
    rect(img, x, y, x + w, y + h, WHITE)
    for xx in range(x, x + w):
        img[y][xx] = DGRAY
        img[y + h - 1][xx] = DGRAY
    for yy in range(y, y + h):
        img[yy][x] = DGRAY
        img[yy][x + w - 1] = DGRAY
    # Eselsohr oben rechts: Dreieck durchsichtig machen, Kante ziehen
    for i in range(ear):
        for xx in range(x + w - ear + i, x + w):
            img[y + i][xx] = T
        img[y + i][x + w - ear + i] = DGRAY
        if i < ear - 1:
            img[y + ear - 1][x + w - ear + i] = DGRAY


def doc_icon(W, H):
    """Dokumentsymbol in der Bildgroesse W x H.

    Die Zahlen je Groesse sind von Hand abgestimmt (Entwurf, von
    Johannes freigegeben): fw/fh ist das vordere Blatt, fx/fy seine
    linke obere Ecke, dx/dy der Versatz je Seite dahinter und ear die
    Groesse des Eselsohrs. Das vordere Blatt ist kleiner als beim
    Programmsymbol, damit die drei Seiten dahinter noch ins Bild
    passen; das Notenmotiv darauf ist entsprechend kleiner."""
    img = [[T] * W for _ in range(H)]
    if W >= 64:
        fw, fh, fx, fy, dx, dy, ear = 40, 29, 4, 9, 4, -3, 6
    elif W >= 48:
        fw, fh, fx, fy, dx, dy, ear = 31, 22, 3, 7, 3, -2, 5
    else:
        fw, fh, fx, fy, dx, dy, ear = 20, 13, 2, 6, 2, -2, 3
    # Drei Seiten hinter dem vorderen Blatt, von hinten nach vorn
    # gezeichnet, damit jede naehere Seite die fernere ueberdeckt und
    # nur ein schmaler Rand von ihr stehen bleibt.
    for i in (3, 2, 1):
        doc_page(img, fx + dx * i, fy + dy * i, fw, fh, 0)
    doc_page(img, fx, fy, fw, fh, ear)
    # Kleineres Notenmotiv auf dem vorderen Blatt: fuenf Linien,
    # Taktstrich am Ende, zwei Achtel mit Balken, eine Viertel und
    # der blaue Cursor davor - wie beim Programmsymbol.
    big = W >= 48
    gap = 3 if W >= 64 else 2
    top = fy + (8 if W >= 64 else 6 if W >= 48 else 3)
    lx0, lx1 = fx + 3, fx + fw - 3
    for k in range(5):
        y = top + k * gap
        for x in range(lx0, lx1):
            img[y][x] = DGRAY
    rect(img, lx1 - 1, top, lx1, top + 4 * gap + 1, BLACK)
    hx = [lx0 + (lx1 - lx0) * f // 100 for f in (24, 46, 72)]
    hy = [top + 3 * gap, top + 2 * gap + gap // 2, top + 2 * gap]
    stem_top = top - (2 if W >= 64 else 1)
    for i, (cx, cy) in enumerate(zip(hx, hy)):
        doc_head(img, cx, cy, big)
        sx = cx + (2 if big else 1)
        st = stem_top if i < 2 else cy - 3 * gap
        rect(img, sx, max(st, fy + 1), sx + 1, cy, BLACK)
    # Balken ueber den beiden Achteln
    rect(img, hx[0] + 2, stem_top, hx[1] + 3,
         stem_top + (2 if W >= 64 else 1), BLACK)
    # Blauer Cursor vor der Viertel
    cx = hx[2] - (4 if W >= 64 else 3)
    rect(img, cx, top - 1, cx + (2 if W >= 64 else 1),
         top + 4 * gap + 2, LBLUE)
    return img


def doc_mini_icon():
    """Mini-Dokumentsymbol 15x15 fuer die Listenansicht (style = tool).

    Bei nur 15x15 Punkten ist das Motiv vereinfacht (Entwurf, von
    Johannes freigegeben): drei Seiten hinter dem vorderen Blatt,
    je zwei Punkte nach rechts und oben versetzt, damit zwischen den
    Blattkanten eine weisse Zeile bzw. Spalte bleibt; das vordere
    Blatt ist 9x9 gross und traegt drei Notenlinien, eine Achtelnote
    und den blauen Cursor. So bleibt es auch klein erkennbar und
    unterscheidet sich vom Programm-Mini (einzelnes Blatt)."""
    img = [[T] * 15 for _ in range(15)]
    # Drei Seiten hinter dem vorderen Blatt, von hinten nach vorn
    for i in (3, 2, 1):
        doc_page(img, 2 * i, 6 - 2 * i, 9, 9, 0)
    doc_page(img, 0, 6, 9, 9, 3)
    # Drei Notenlinien auf dem vorderen Blatt
    for k in range(3):
        y = 9 + 2 * k
        for x in range(1, 8):
            img[y][x] = DGRAY
    # Eine Achtelnote: Kopf, Hals und Faehnchen
    doc_head(img, 3, 12, False)
    rect(img, 4, 8, 5, 12, BLACK)
    rect(img, 4, 8, 7, 9, BLACK)
    # Blauer Cursor rechts daneben
    rect(img, 7, 9, 8, 14, LBLUE)
    return img


SIZES = [
    ('NLargeIconMoniker', 'large', 'icon', 64, 40, 46, 38),
    ('NSmallIconMoniker', 'standard', 'icon', 48, 30, 36, 29),
    ('NTinyIconMoniker', 'tiny', 'icon', 32, 20, 24, 20),
    ('NMiniIconMoniker', 'tiny', 'tool', 15, 15, 13, 15),
]

# Dokumentsymbol in denselben drei Bildgroessen wie das Programm,
# dazu das Mini 15x15 (style = tool): Das braucht der GeoManager
# fuer die Listenansicht ("Names and Details"), sonst bleibt dort
# die Stelle vor dem Dokumentnamen leer.
DOC_SIZES = [
    ('NDocLargeIconMoniker', 'large', 'icon', 64, 40),
    ('NDocSmallIconMoniker', 'standard', 'icon', 48, 30),
    ('NDocTinyIconMoniker', 'tiny', 'icon', 32, 20),
    ('NDocMiniIconMoniker', 'tiny', 'tool', 15, 15),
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
# Danach die Dokument-Moniker anhaengen. Sie stehen in derselben Datei
# nicon.goh; notensat.goc verweist in NDocMonikerList darauf. Die
# Programm-Moniker oben bleiben dadurch unveraendert am Dateianfang.
doc_imgs = []
for name, size, style, W, H in DOC_SIZES:
    # Das Mini hat seine eigene, vereinfachte Zeichnung (siehe oben)
    img = doc_mini_icon() if W == 15 else doc_icon(W, H)
    doc_imgs.append(img)
    d = bitmap(img)
    parts.append('@visMoniker %s = {\n    size = %s;\n    style = %s;\n    aspectRatio = normal;\n'
                 '    color = color4;\n    cachedSize = %d, %d;\n    gstring {\n'
                 '\tGSDrawBitmapAtCP(%d),\n\tBitmap(%d, %d, BMC_UNCOMPACTED, (BMF_4BIT | BMT_MASK)),\n'
                 '%s,\n\tGSEndString()\n    }\n}\n\n' % (name, size, style, W, H, len(d) + 6, W, H, fmt(d)))
with open(os.path.join(here, '..', 'Notensatz', 'Art', 'nicon.goh'), 'w') as f:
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

# Vorschau des Dokumentsymbols im selben Aufbau (weiss oben, grau
# unten), aber fuenffach vergroessert, damit man die gestapelten
# Seiten und das kleinere Motiv gut erkennen kann.
scale, pad = 5, 24
width = sum(len(i[0]) * scale for i in doc_imgs) + pad * (len(doc_imgs) + 1)
height = 40 * scale + pad * 2
prev = Image.new('RGB', (width, height * 2), (255, 255, 255))
for r, bg in enumerate(((255, 255, 255), (170, 170, 170))):
    canvas = Image.new('RGB', (width, height), bg)
    x = pad
    for img in doc_imgs:
        im = to_image(img, bg).resize((len(img[0]) * scale, len(img) * scale),
                                      Image.NEAREST)
        canvas.paste(im, (x, pad + (40 - len(img)) * scale // 2))
        x += len(img[0]) * scale + pad
    prev.paste(canvas, (0, r * height))
prev.save(os.path.join(here, '..', 'icon', 'dokument-vorschau.png'))

# Eigene Vorschau des Mini-Symbols, stark vergroessert und neben dem
# Programm-Mini (links), damit man den Unterschied - einzelnes Blatt
# gegen gestapelte Seiten - auch bei 15x15 Punkten gut sieht.
mini_scale, mini_pad = 30, 40
mini_w = mini_pad * 3 + 15 * mini_scale * 2
mini_h = mini_pad * 2 + 15 * mini_scale
prev = Image.new('RGB', (mini_w, mini_h * 2), (255, 255, 255))
for r, bg in enumerate(((255, 255, 255), (170, 170, 170))):
    canvas = Image.new('RGB', (mini_w, mini_h), bg)
    for x, img in ((mini_pad, imgs[-1]),
                   (mini_pad * 2 + 15 * mini_scale, doc_imgs[-1])):
        im = to_image(img, bg).resize((15 * mini_scale, 15 * mini_scale),
                                      Image.NEAREST)
        canvas.paste(im, (x, mini_pad))
    prev.paste(canvas, (0, r * mini_h))
prev.save(os.path.join(here, '..', 'icon', 'dokument-mini-vorschau.png'))
print('nicon.goh, notensatz-64x40.pcx, vorschau.png, '
      'dokument-vorschau.png und dokument-mini-vorschau.png geschrieben')
