#!/usr/bin/env python3
"""Gibt der Hilfe das Aussehen der aktuellen PC/GEOS-Hilfen (GeoDraw, Icon
Editor): schraege fette Ueberschrift mit Linie, URW Sans, Themen mit blauem
Pfeil und blauem Titel, Absatzabstaende statt Leerzeilen.

  hilfe_gestalten.py EIN AUS de|en

Aufbau der Datei: siehe hilfe_ergaenzen.py. Die Formate stehen als Tabellen
(Element-Arrays) in der Datei; die Nummern unten sind Eintraege darin. Der
Pfeil ist eine Grafik, die die Hilfe aus der Vorlage schon mitbringt: im Text
steht dafuer das Zeichen 0x1A (C_GRAPHIC), in der Grafik-Tabelle seine Nummer.
2027 (c) Johannes Moeller, Syhra - SPDX-License-Identifier: Apache-2.0
"""
import re, struct, sys

# Zeichenformate (Block 0xd4)
Z_TEXT, Z_KLEIN, Z_TITEL, Z_FETT, Z_LINK = 1, 3, 15, 21, 8
# Absatzformate (Block 0xf8)
A_ENG, A_TITEL, A_TEXT, A_PUNKT, A_PUNKT_LETZTER = 1, 4, 36, 33, 34
A_THEMA = 11                                # wird hier angelegt: Kopie von 34, Einzug fuer den Pfeil
THEMA_LINKS, THEMA_PFEIL, THEMA_UNTEN = 0x1b0, 0xd8, 0x30   # 1/8 Punkt
PFEIL = 2                                   # Grafik (Block 0x11c)
KEINE = 0xffff
SEITEN, ZEICHEN, ABSAETZE, NAMEN = 0xb0, 0xd4, 0xf8, 0x1ac  # Bloecke der Datei
FID_BERKELEY, FID_URW_SANS = 0x0202, 0x1200

# Schreibfehler und Reste aus frueheren Fassungen
KORREKTUR = {
    'de': [('mikro, tiny, klein', 'mikro, sehr klein, klein'), ('Neu, öffnen', 'Neu, Öffnen'),
           ('beim öffnen', 'beim Öffnen'), ('Aus- schneiden', 'Ausschneiden'),
           ('den Notennamen der Ton', 'den Notennamen; der Ton'),
           ('Pfeil links/rechts Cursor;', 'Pfeil links/rechts: Cursor bewegen;'),
           ('Pfeil links/rechts andere Note', 'Pfeil links/rechts: andere Note'),
           ('Rückschritt / Entf Note', 'Rückschritt / Entf: Note'),
           ('# oder + erhöht', '# oder +: erhöht')],
    'en': []}


def bloecke(d):
    hs, hp = struct.unpack_from('<HI', d, 258)
    H = 256 + hp
    return H, hs, [H + i for i in range(32, hs - 11, 12) if d[H + i + 2] & 1]


def stuecke(B):
    """Chunks eines LMem-Blocks"""
    tab, = struct.unpack_from('<H', B, 2)
    anz, = struct.unpack_from('<H', B, 10)
    r = []
    for k in range(anz):
        p, = struct.unpack_from('<H', B, tab + 2 * k)
        r.append(None if p in (0, 0xffff) else B[p:p + struct.unpack_from('<H', B, p - 2)[0] - 2])
    return tab, r


def lesen(it):
    """Seite -> Text, Zeichen- und Typ-Format je Zeichen"""
    n, = struct.unpack_from('<H', it, 2)
    text = it[4:4 + n - 1].decode('mac_roman')
    o, tab = 4 + n, []
    while o < len(it):
        size, anz = struct.unpack_from('<HH', it, o)
        o += 2
        L = [(int.from_bytes(it[o + 12 + 5 * i:o + 15 + 5 * i], 'little'),
              struct.unpack_from('<H', it, o + 15 + 5 * i)[0]) for i in range(anz)]
        tab.append((it[o + 8:o + 12], L))
        o += size
    def je_zeichen(L):
        r = []
        for (a, f), (b, _) in zip(L, L[1:] + [(0xffffff, 0)]):
            r += [f] * (min(b, len(text)) - a)
        return r
    return text, je_zeichen(tab[0][1]), je_zeichen(tab[2][1]), [t[0] for t in tab]


def schreiben(kopf, abs_, flags):
    """Absaetze [(Absatzformat, [(Text, Zeichen, Typ, Grafik)])] -> Seite"""
    text, L = '', ([], [], [], [])
    def lauf(i, wert):
        if not L[i] or L[i][-1][1] != wert: L[i].append((len(text), wert))
    for a, teile in abs_:
        lauf(1, a)
        for t, z, typ, g in teile:
            lauf(0, z)
            lauf(2, typ)
            if g is not None: L[3].append((len(text), g))
            text += t
        text += '\r'
    b = text.encode('mac_roman') + b'\0'
    r = flags + struct.pack('<H', len(b)) + b
    for i in range(4):
        L[i].append((0xffffff, KEINE))
        r += struct.pack('<5H', 12 + 5 * len(L[i]), len(L[i]), 5, 0, 12) + kopf[i]
        for p, f in L[i]: r += p.to_bytes(3, 'little') + struct.pack('<H', f)
    return r


def main(ein, aus, sprache):
    d = bytearray(open(ein, 'rb').read())
    H, hs, eintr = bloecke(d)
    def block(nr):
        size, pos = struct.unpack_from('<HI', d, H + nr + 6)
        return 256 + pos, size
    A, size = block(SEITEN)
    B = bytes(d[A:A + size])
    tab, ch = stuecke(B)
    # Namen der Seiten (TOC, EINGABE ...) in der Reihenfolge der Seiten ab 2
    a, n = block(NAMEN)
    _, c = stuecke(bytes(d[a:a + n]))
    anz, = struct.unpack_from('<H', c[0])
    offs = struct.unpack_from('<%dH' % anz, c[0], 12)
    namen = {}
    for k in range(anz):
        e = c[0][offs[k]:offs[k + 1] if k + 1 < anz else len(c[0])]
        if len(e) > 20 and e[2] != 0xff: namen[e[19:].decode('ascii')] = len(namen) + 2
    alt = {nr: lesen(ch[nr]) for nr in namen.values()}
    titel = {name: alt[nr][0].split('\r')[0] for name, nr in namen.items()}
    # Verweise: Typ-Format je Name, aus dem alten Inhaltsverzeichnis
    t, _, typ, _ = alt[namen['TOC']]
    link = {name: typ[t.index(name)] for name in namen if name != 'TOC'}

    for name, nr in namen.items():
        t, z, typ, kopf = alt[nr]
        seite, p = [], 0
        for zeile in t.split('\r'):
            von, p = p, p + len(zeile) + 1
            if not zeile.strip(): continue
            if von == 0:
                seite.append((A_TITEL, [(zeile, Z_TITEL, 0, None)]))
                seite.append((A_ENG, [(' ', Z_KLEIN, 0, None)]))      # Abstand unter der Linie
                continue
            punkt = zeile.startswith('\u2022\t')
            m = re.fullmatch('\u2022\t(.*): (\\w+)\\s*', zeile)
            if name == 'TOC' and m:
                seite.append((A_THEMA, [('\x1a', Z_TEXT, 0, PFEIL), ('\t', Z_TEXT, 0, None),
                                        (m[1], Z_LINK, link[m[2]], None)]))
                continue
            # gleiche Formate zusammenfassen: nur fett oder nicht
            zeile = zeile.rstrip()
            teile = []
            # Stichwort am Absatzanfang fett, sonst nur, was schon fett war
            m = None if punkt or name == 'TOC' else re.match(r'[^.;:]{2,40}(?::(?= |$)|$)', zeile)
            for i, zch in enumerate(zeile):
                f = Z_FETT if (i < m.end() if m else z[von + i] == Z_FETT and name != 'TOC') else Z_TEXT
                if teile and teile[-1][1] == f: teile[-1][0] += zch
                else: teile.append([zch, f])
            neu = []
            for s, f in teile:
                for o, w in KORREKTUR[sprache]: s = s.replace(o, w)
                s = re.sub(r'auf der Seite (?=[A-Z]{5})', 'unter Seite ', s)
                s = re.sub(r'\bon page (?=[A-Z]{5})', 'under page ', s)
                q = 0
                for v in re.finditer(r'(?:Seite|page) (%s)\b' % '|'.join(link), s):
                    neu += [(s[q:v.start()], f, 0, None), (titel[v[1]], Z_LINK, link[v[1]], None)]
                    q = v.end()
                neu.append((s[q:], f, 0, None))
            seite.append((A_PUNKT if punkt else A_TEXT, [x for x in neu if x[0]]))
        # Abstand nach dem letzten Punkt einer Liste
        for i, (a, x) in enumerate(seite):
            if a == A_PUNKT and (i + 1 == len(seite) or seite[i + 1][0] != A_PUNKT): seite[i] = (A_PUNKT_LETZTER, x)
        ganz = ''.join(x[0] for _, s in seite for x in s)
        assert not [n for n in link if n in ganz], (name, [n for n in link if n in ganz])
        ch[nr] = schreiben(kopf, seite, ch[nr][:2])

    # Schrift in den Zeichenformaten
    a, n = block(ZEICHEN)
    s, = struct.unpack_from('<H', d, a + struct.unpack_from('<H', d, a + 2)[0])
    anz, gr, _, off = struct.unpack_from('<4H', d, a + s)
    for k in range(anz):
        q = a + s + off + gr * k
        if d[q + 2] != 0xff and struct.unpack_from('<H', d, q + 5)[0] == FID_BERKELEY:
            struct.pack_into('<H', d, q + 5, FID_URW_SANS)

    # Absatzformat der Themen: Kopie mit eigenem Einzug
    a, n = block(ABSAETZE)
    s, = struct.unpack_from('<H', d, a + struct.unpack_from('<H', d, a + 2)[0])
    von, nach = (a + s + struct.unpack_from('<H', d, a + s + 12 + 2 * k)[0] for k in (A_PUNKT_LETZTER, A_THEMA))
    laenge = struct.unpack_from('<H', d, a + s + 12 + 2 * (A_THEMA + 1))[0] - struct.unpack_from('<H', d, a + s + 12 + 2 * A_THEMA)[0]
    assert d[nach + 2] != 0xff and laenge == 72, laenge
    d[nach:nach + laenge] = d[von:von + laenge]
    struct.pack_into('<H', d, nach + 13, THEMA_LINKS)
    struct.pack_into('<H', d, nach + 17, THEMA_PFEIL)
    struct.pack_into('<H', d, nach + 25, THEMA_UNTEN)

    # Seitenblock neu packen, Bloecke dahinter ruecken (wie hilfe_ergaenzen.py)
    pos, e = A - 256, H + SEITEN
    erste = min(struct.unpack_from('<H', B, tab + 2 * k)[0] for k in range(len(ch)) if ch[k] is not None)
    N = bytearray(B[:erste - 2])
    for k, c in enumerate(ch):
        if c is None: continue
        struct.pack_into('<H', N, tab + 2 * k, len(N) + 2)
        N += struct.pack('<H', len(c) + 2) + c
        N += b'\0' * (-len(N) % 4)
    struct.pack_into('<H', N, 8, len(N))
    N += b'\0' * (-len(N) % 16)
    delta = len(N) - size
    assert len(N) < 0x7ff0
    for a in eintr:
        _, p = struct.unpack_from('<HI', d, a + 6)
        if p > pos: struct.pack_into('<I', d, a + 8, p + delta)
    frei, = struct.unpack_from('<H', d, H + 2)
    while frei:
        p, = struct.unpack_from('<I', d, H + frei + 8)
        if p > pos: struct.pack_into('<I', d, H + frei + 8, p + delta)
        frei, = struct.unpack_from('<H', d, H + frei)
    struct.pack_into('<H', d, e + 6, len(N))
    used, = struct.unpack_from('<I', d, H + 24)
    struct.pack_into('<I', d, H + 24, used + delta)
    struct.pack_into('<I', d, 260, H - 256 + delta)
    d[A:A + size] = N
    open(aus, 'wb').write(d)
    print(aus, len(d), 'Byte, Seitenblock', size, '->', len(N))


if __name__ == '__main__': main(*sys.argv[1:4])
