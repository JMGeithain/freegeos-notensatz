#!/usr/bin/env python3
"""Erzeugt Notensatz/Art/nglyph.goh: die Notenzeichen als Vielecke.

Einheit: 1/32 Linienabstand (sp), x nach rechts, y nach unten.
Ein Zeichen mit Loch (halbe/ganze Note, b) besteht aus Aussen- und
Innenkontur in EINER Punktliste; GrFillPolygon mit ODD_EVEN laesst
das Innere dann frei."""
import math, os

U = 32

def ell(a, b, rot_deg, n=20, cx=0.0, cy=0.0, rev=False):
    r = math.radians(rot_deg)
    pts = []
    for i in range(n):
        t = 2 * math.pi * i / n
        x, y = a * math.cos(t), b * math.sin(t)
        pts.append((cx + x * math.cos(r) - y * math.sin(r),
                    cy + x * math.sin(r) + y * math.cos(r)))
    return pts[::-1] if rev else pts

def bez(p0, p1, p2, p3, n=8, first=True):
    out = []
    for i in range(0 if first else 1, n + 1):
        t = i / n
        u = 1 - t
        out.append((u**3*p0[0] + 3*u*u*t*p1[0] + 3*u*t*t*p2[0] + t**3*p3[0],
                    u**3*p0[1] + 3*u*u*t*p1[1] + 3*u*t*t*p2[1] + t**3*p3[1]))
    return out

def with_hole(outer, inner):
    # Aussenkontur, zurueck zum Start, Innenkontur, zurueck: Steg ohne Flaeche
    return outer + [outer[0]] + inner + [inner[0]]

def q(pts):
    return [(int(round(x * U)), int(round(y * U))) for x, y in pts]

G = {}
# Notenkoepfe (Mitte = 0,0)
G['headBlack'] = ell(0.62, 0.47, -20)
G['headHalf'] = with_hole(ell(0.62, 0.47, -20), ell(0.50, 0.19, -32, rev=True))
G['headWhole'] = with_hole(ell(0.80, 0.50, 0, 24), ell(0.34, 0.27, 55, 16, rev=True))

# Faehnchen fuer Hals nach oben: (0,0) = Halsende, Hals links davon
fl = bez((0, 0), (0.05, 0.9), (1.25, 1.2), (0.95, 3.0), 10)
fl += bez((0.95, 3.0), (1.05, 1.9), (0.45, 1.5), (0, 1.15), 8, False)
G['flag'] = fl

# Viertelpause (Mitte der Notenzeile = 0,0)
G['restQ'] = [(-0.35, -1.5), (0.40, -0.65), (0.05, -0.15), (0.45, 0.55),
              (-0.05, 0.40), (0.25, 1.40), (-0.45, 0.70), (-0.05, 0.55),
              (-0.40, 0.00), (0.0, -0.45), (-0.45, -1.05)]

# Haken der Achtelpause: (0,0) = oberes Ende des Schraegstrichs
hk = ell(0.24, 0.24, 0, 12, -0.62, 0.22)
i0 = max(range(len(hk)), key=lambda i: hk[i][1])     # unterster Punkt
hk = hk[i0:] + hk[:i0]
hook = hk + bez((-0.62, 0.46), (-0.25, 0.50), (-0.05, 0.25), (0.05, -0.02), 6, False)
hook += bez((0.05, -0.02), (-0.15, 0.30), (-0.45, 0.36), (-0.62, 0.30), 6)
G['restHook'] = hook

# b: Hals links bei x=0, Bauch um die Tonhoehe (y=0)
fo = [(0, -1.8), (0.10, -1.8), (0.10, -0.25)]
fo += bez((0.10, -0.25), (0.55, -0.70), (0.95, -0.40), (0.85, -0.05), 6, False)
fo += bez((0.85, -0.05), (0.75, 0.25), (0.35, 0.40), (0, 0.55), 6, False)
fi = bez((0.10, 0.36), (0.40, 0.20), (0.62, 0.05), (0.62, -0.12), 6)
fi += bez((0.62, -0.12), (0.62, -0.38), (0.30, -0.32), (0.10, -0.08), 5, False)
G['flat'] = with_hole(fo, fi)

# Altschluessel (C): Mitte = mittlere Linie, links bei x=0
c = [(0, -2.0), (0.42, -2.0), (0.42, 2.0), (0, 2.0)]
G['cBar'] = c
up = bez((0.85, -0.05), (1.05, -0.5), (1.15, -1.0), (1.4, -1.35), 6)
up += bez((1.4, -1.35), (1.7, -1.8), (2.6, -2.2), (2.6, -1.2), 8, False)
up += bez((2.6, -1.2), (2.6, -0.6), (2.0, -0.6), (1.95, -1.05), 5, False)
up += [(2.15, -1.15), (2.25, -1.45)]
up += bez((2.25, -1.45), (2.2, -1.85), (1.6, -1.7), (1.45, -1.05), 6, False)
up += bez((1.45, -1.05), (1.35, -0.6), (1.15, -0.2), (0.85, -0.05), 5, False)
G['cUp'] = up
G['cDown'] = [(x, -y) for x, y in up[::-1]]

# geschweifte Klammer: x in 1/32 sp, y in 1/128 der Hoehe (0 .. 127)
br = bez((0.9, 0), (0.1, 6), (0.9, 50), (0.0, 64), 12)
br += bez((0.0, 64), (0.9, 78), (0.1, 122), (0.9, 128), 12, False)
br += bez((0.9, 128), (0.45, 120), (1.15, 76), (0.18, 64), 12, False)
br += bez((0.18, 64), (1.15, 52), (0.45, 8), (0.9, 0), 12, False)
BRACE = [(int(round(x * U)), min(127, int(round(y * 127 / 128)))) for x, y in br]

out = ['/* Erzeugt von tools/gen_glyphs.py - nicht von Hand aendern.',
       ' * Notenzeichen als Vielecke, Einheit 1/32 Linienabstand. */', '',
       '@start GlyphData, data;', '']
for k, v in G.items():
    p = q(v)
    out.append('#define N_%s %d' % (k.upper(), len(p)))
    out.append('@chunk OutlinePoint Glyph%sOutline[] = {' % (k[0].upper() + k[1:]))
    for i in range(0, len(p), 6):
        out.append('    ' + ' '.join('{%d,%d},' % xy for xy in p[i:i + 6]))
    out.append('};')
out.append('#define N_BRACE %d' % len(BRACE))
out.append('@chunk OutlinePoint GlyphBraceOutline[] = {')
for i in range(0, len(BRACE), 6):
    out.append('    ' + ' '.join('{%d,%d},' % xy for xy in BRACE[i:i + 6]))
out.append('};')
out += ['', '@end GlyphData;']
here = os.path.dirname(os.path.abspath(__file__))
open(os.path.join(here, '..', 'Notensatz', 'Art', 'nglyph.goh'), 'w').write('\n'.join(out) + '\n')
for k, v in G.items():
    assert all(-128 <= a <= 127 and -128 <= b <= 127 for a, b in q(v)), k
print('nglyph.goh:', {k: len(v) for k, v in G.items()}, 'brace', len(BRACE))
