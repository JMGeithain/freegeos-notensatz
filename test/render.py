#!/usr/bin/env python3
"""Malt die Zeichenprotokolle des Notensatz-Pruefstands (out/*.log) mit
cairo als PNG: Vielecke (gerade/ungerade gefuellt), Linien, Rechtecke,
Ellipsen, Text; dazu Verschieben/Vergroessern wie im GState."""
import glob, os, sys
import cairocffi as cairo

GEOS = [(0,0,0),(0,0,170),(0,170,0),(0,170,170),(170,0,0),(170,0,170),(170,85,0),
        (170,170,170),(85,85,85),(85,85,255),(85,255,85),(85,255,255),(255,85,85),
        (255,85,255),(255,255,85),(255,255,255)]
GEOSCH = {0x80: 'Ä', 0x85: 'Ö', 0x86: 'Ü', 0x8a: 'ä', 0x9a: 'ö', 0x9f: 'ü', 0xa7: 'ß', 0xb7: '·'}


def col(a):
    f, r, g, b = map(int, a)
    c = GEOS[r] if f == 0 else (r, g, b)
    return tuple(v / 255 for v in c)


def render(path):
    # Some harness logs contain escaped line endings (the two characters
    # "\\n") instead of real newlines. Normalize them before parsing.
    with open(path, encoding='latin-1') as log_file:
        content = log_file.read()
    content = content.replace("\\r\\n", "\n").replace("\\n", "\n")
    lines = content.splitlines()
    if not lines:
        raise ValueError(f"{path}: empty drawing log")
    header = lines[0].split()
    if len(header) < 3 or header[0] != 'SIZE':
        raise ValueError(f"{path}: expected 'SIZE <width> <height>' header, got: {lines[0]!r}")
    W, H = map(int, header[1:3])
    surf = cairo.ImageSurface(cairo.FORMAT_RGB24, W, H)
    cr = cairo.Context(surf)
    cr.set_source_rgb(0.75, 0.75, 0.75)
    cr.paint()
    area = line = text = (0, 0, 0)
    lw = 1.0
    size = 12
    fid = 0x1000
    bold = ital = False
    base = False
    stack = []
    for l in lines[1:]:
        if not l:
            continue
        p = l.split()
        c, a = p[0], p[1:]
        if c == 'AREA': area = col(a)
        elif c == 'LCOL': line = col(a)
        elif c == 'TCOL': text = col(a)
        elif c == 'LW': lw = float(a[0])
        elif c == 'FONT': size, fid = int(a[0]), int(a[1])
        elif c == 'STYLE':
            st, rs = int(a[0]), int(a[1])
            bold = (bold or bool(st & 0x20)) and not (rs & 0x20)
            ital = (ital or bool(st & 0x10)) and not (rs & 0x10)
        elif c == 'TMODE':
            st, rs = int(a[0]), int(a[1])
            if st & 8: base = True
            if rs & 8: base = False
        elif c == 'SAVE':
            cr.save(); stack.append((area, line, text, lw, size, fid, bold, ital, base))
        elif c == 'RESTORE':
            cr.restore(); area, line, text, lw, size, fid, bold, ital, base = stack.pop()
        elif c == 'TRANS': cr.translate(float(a[0]), float(a[1]))
        elif c == 'SCALE': cr.scale(float(a[0]), float(a[1]))
        elif c == 'FRECT':
            x0, y0, x1, y1 = map(int, a)
            cr.set_source_rgb(*area); cr.rectangle(x0, y0, x1 - x0, y1 - y0); cr.fill()
        elif c in ('FELL', 'DELL'):
            x0, y0, x1, y1 = map(int, a)
            cr.save(); cr.translate((x0 + x1) / 2, (y0 + y1) / 2)
            cr.scale(max(0.5, (x1 - x0) / 2), max(0.5, (y1 - y0) / 2))
            cr.arc(0, 0, 1, 0, 6.2832); cr.restore()
            if c == 'FELL':
                cr.set_source_rgb(*area); cr.fill()
            else:
                cr.set_source_rgb(*line); cr.set_line_width(lw); cr.stroke()
        elif c == 'LINE':
            x0, y0, x1, y1 = map(int, a)
            dev = cr.user_to_device_distance(lw, 0)[0]
            cr.set_line_width(lw if dev >= 1 else cr.device_to_user_distance(1, 0)[0])
            cr.set_line_cap(cairo.LINE_CAP_BUTT)
            cr.set_source_rgb(*line); cr.move_to(x0, y0); cr.line_to(x1, y1); cr.stroke()
        elif c == 'FPOLY':
            n = int(a[0])
            cr.move_to(int(a[1]), int(a[2]))
            for i in range(1, n):
                cr.line_to(int(a[1 + 2 * i]), int(a[2 + 2 * i]))
            cr.close_path()
            cr.set_fill_rule(cairo.FILL_RULE_EVEN_ODD)
            cr.set_source_rgb(*area); cr.fill()
        elif c == 'TEXT':
            x, y = int(a[0]), int(a[1])
            s = l.split(' ', 3)[3] if len(l.split(' ', 3)) > 3 else ''
            s = ''.join(GEOSCH.get(ord(ch), ch) for ch in s)
            fam = 'Liberation Serif' if fid == 0x1000 else 'DejaVu Sans'
            cr.select_font_face(fam, cairo.FONT_SLANT_ITALIC if ital else cairo.FONT_SLANT_NORMAL,
                                cairo.FONT_WEIGHT_BOLD if bold else cairo.FONT_WEIGHT_NORMAL)
            cr.set_font_size(size)
            cr.set_source_rgb(*text)
            cr.move_to(x, y if base else y + size * 0.8)
            cr.show_text(s)
    out = path[:-4] + '.png'
    surf.write_to_png(out)
    return out


if __name__ == '__main__':
    files = sys.argv[1:] or sorted(glob.glob(os.path.join(os.path.dirname(__file__) or '.', 'out', '*.log')))
    for f in files:
        print(render(f))
