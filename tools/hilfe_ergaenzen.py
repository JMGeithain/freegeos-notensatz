#!/usr/bin/env python3
"""Fuegt Zeilen in eine fertige PC/GEOS-Hilfedatei (*.000) ein.

Aufbau, soweit hier noetig: VM-Datei mit unkomprimierten Seiten. Alle
Seiten liegen in einem LMem-Block (DB-Eintraege). Ein Eintrag ist
  word Merkmale, word Textlaenge (mit 0 am Ende), Text,
danach vier Laeufe-Tabellen (Zeichen, Absatz, Typ, Grafik):
  word Groesse, 12 Byte Kopf (erstes Wort = Anzahl), je Lauf 5 Byte:
  Textposition (3 Byte) und Kennung (2 Byte).
Eingefuegt wird nur am Absatzanfang; Laeufe dahinter ruecken mit.

  hilfe_ergaenzen.py EIN AUS AENDERUNGEN.json
JSON: Liste von [Seitentitel, Zeile davor (oder "" = Seitenende), neuer Text];
mit "ersetzen" als viertem Wert ist das zweite die Stelle, die wegfaellt.
Zeilenende im neuen Text: \\n, Aufzaehlung: "- " am Zeilenanfang.
2026 (c) Johannes Moeller, Syhra - SPDX-License-Identifier: Apache-2.0
"""
import json, struct, sys

# GEOS-Zeichensatz entspricht hier Mac Roman
def geos(s):
    out = []
    for z in s.split('\n'):
        out.append('\u2022\t' + z[2:] if z.startswith('- ') else z)
    return '\r'.join(out).encode('mac_roman')

def seite_aendern(it, davor, neu, ersetzen=False):
    fl, n = struct.unpack_from('<HH', it)
    text, rest = it[4:4 + n], bytearray(it[4 + n:])
    weg = 0
    if ersetzen:
        d = geos(davor)
        assert text.count(d) == 1, (davor, text.count(d))
        pos, weg = text.index(d), len(d)
    elif davor:
        d = geos(davor) + b'\r'
        assert text.count(d) == 1, (davor, text.count(d))
        pos = text.index(d) + len(d)
    else:
        assert text.endswith(b'\r\0')
        pos = n - 1
    text = text[:pos] + neu + text[pos + weg:]
    o = 0
    while o < len(rest):                        # alle Laeufe-Tabellen
        size, = struct.unpack_from('<H', rest, o); o += 2
        cnt, esz, _, off = struct.unpack_from('<4H', rest, o)
        assert esz == 5 and off == 12 and size == off + 5 * cnt, (size, cnt, esz, off)
        for i in range(cnt):
            q = o + off + 5 * i
            p = int.from_bytes(rest[q:q + 3], 'little')
            if p != 0xffffff and p >= pos + weg:
                rest[q:q + 3] = (p + len(neu) - weg).to_bytes(3, 'little')
        o += size
    return struct.pack('<HH', fl, len(text)) + text + bytes(rest)

def main(ein, aus, liste):
    d = bytearray(open(ein, 'rb').read())
    hs, hp = struct.unpack_from('<HI', d, 258)
    H = 256 + hp
    eintr = [H + i for i in range(32, hs - 11, 12) if d[H + i + 2] & 1]
    # groesster belegter Block = Seiten
    e = max(eintr, key=lambda a: struct.unpack_from('<H', d, a + 6)[0])
    size, pos = struct.unpack_from('<HI', d, e + 6)
    A = 256 + pos
    B = bytes(d[A:A + size])
    tab, = struct.unpack_from('<H', B, 2); anz, = struct.unpack_from('<H', B, 10)
    ende, = struct.unpack_from('<H', B, 8); assert B[12:16] == b'\0' * 4   # nichts frei
    ch = []
    for k in range(anz):
        p, = struct.unpack_from('<H', B, tab + 2 * k)
        ch.append(None if p in (0, 0xffff) else B[p:p + struct.unpack_from('<H', B, p - 2)[0] - 2])
    for titel, davor, neu, *art in json.load(open(liste, encoding='utf8')):
        t = geos(titel) + b'\r'
        k = [i for i, c in enumerate(ch) if c and c[4:4 + len(t)] == t]
        assert len(k) == 1, (titel, k)
        ch[k[0]] = seite_aendern(ch[k[0]], davor, geos(neu), art == ['ersetzen'])
    # Block neu packen: Kopf und Tabelle wie gehabt, Stuecke auf 4 Byte
    erste = min(struct.unpack_from('<H', B, tab + 2 * k)[0] for k in range(anz) if ch[k] is not None)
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
    for a in eintr:                             # Bloecke dahinter ruecken
        s, p = struct.unpack_from('<HI', d, a + 6)
        if p > pos: struct.pack_into('<I', d, a + 8, p + delta)
    frei, = struct.unpack_from('<H', d, H + 2)  # Liste freier Bereiche
    while frei:
        p, = struct.unpack_from('<I', d, H + frei + 8)
        if p > pos: struct.pack_into('<I', d, H + frei + 8, p + delta)
        frei, = struct.unpack_from('<H', d, H + frei)
    struct.pack_into('<H', d, e + 6, len(N))
    used, = struct.unpack_from('<I', d, H + 24); struct.pack_into('<I', d, H + 24, used + delta)
    struct.pack_into('<I', d, 260, hp + delta)
    d[A:A + size] = N
    open(aus, 'wb').write(d)
    print(aus, len(d), 'Byte, Seitenblock', size, '->', len(N))

if __name__ == '__main__': main(*sys.argv[1:4])
