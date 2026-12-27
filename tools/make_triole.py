#!/usr/bin/env python3
"""Werkzeug-Symbol "Triole" (15 x 15, 16 Farben mit Maske): drei Noten
am Balken, darueber eine 3. Schreibt NToolTriMoniker ans Ende von
Notensatz/Art/ntool.goh (oder ersetzt es dort)."""
import os, re
BILD = """
.....#####.....
.........#.....
......####.....
.........#.....
.....#####.....
...............
..###########..
..###########..
..#....#....#..
..#....#....#..
..#....#....#..
..#....#....#..
###..###..###..
###..###..###..
...............
""".split()
assert len(BILD) == 15 and all(len(z) == 15 for z in BILD)
d = []
for z in BILD:
    m = sum(1 << (15 - i) for i, c in enumerate(z) if c == '#')
    d += [m >> 8, m & 255] + [0] * 8            # Maske, dann Farbe 0 = schwarz
rows = ['\t\t' + ' '.join('0x%02x,' % b for b in d[i:i + 16]) for i in range(0, len(d), 16)]
txt = ('@visMoniker NToolTriMoniker = {\n    size = tiny;\n    style = tool;\n'
       '    aspectRatio = normal;\n    color = color4;\n    cachedSize = 15, 15;\n'
       '    gstring {\n\tGSDrawBitmapAtCP(156),\n'
       '\tBitmap(15, 15, BMC_UNCOMPACTED, (BMF_4BIT | BMT_MASK)),\n'
       + '\n'.join(rows) + '\n\tGSEndString()\n    }\n}\n')
fn = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Notensatz', 'Art', 'ntool.goh')
s = open(fn, encoding='latin-1').read()
s = re.sub(r'\n*@visMoniker NToolTriMoniker = \{.*?\n\}\n', '\n', s, flags=re.S).rstrip('\n')
open(fn, 'w', encoding='latin-1').write(s + '\n\n' + txt)
