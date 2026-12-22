#!/usr/bin/env python3
"""Test-MIDI-Dateien fuer den MIDI-Import (out/MI_*.MID), so geschrieben,
wie es andere Programme tun: Laufstatus, "Ton an" mit Anschlag 0 als
"aus", ungenaue Zeiten, fremde Bloecke."""
import os, struct

DIV = 480
here = os.path.dirname(os.path.abspath(__file__))
out = os.path.join(here, 'out')
os.makedirs(out, exist_ok=True)


def vlq(v):
    b = [v & 0x7f]
    v >>= 7
    while v:
        b.insert(0, 0x80 | (v & 0x7f))
        v >>= 7
    return bytes(b)


def track(events):
    """events: Liste (zeit, bytes); sortiert, mit Laufstatus geschrieben"""
    events = sorted(events, key=lambda e: (e[0], e[2] if len(e) > 2 else 0))
    data = b''
    last = 0
    status = None
    for ev in events:
        t, raw = ev[0], ev[1]
        data += vlq(t - last)
        last = t
        if raw[0] < 0xf0 and raw[0] == status:
            data += raw[1:]                 # Laufstatus
        else:
            data += raw
            status = raw[0] if raw[0] < 0xf0 else None
    data += b'\x00\xff\x2f\x00'
    return b'MTrk' + struct.pack('>I', len(data)) + data


def meta(t, typ, payload):
    return (t, bytes([0xff, typ]) + vlq(len(payload)) + payload, -1)


def notes(lst, ch=0, jitter=False):
    """lst: (start_viertel, dauer_viertel, tonnummer); Ende als 'an' mit 0"""
    ev = []
    for i, (s, d, p) in enumerate(lst):
        j = ((i * 7) % 5 - 2) * 6 if jitter else 0      # bis +-12 Ticks daneben
        a = int(s * DIV) + j
        b = int((s + d) * DIV) - 10 + j
        ev.append((max(a, 0), bytes([0x90 | ch, p, 90]), 1))
        ev.append((b, bytes([0x90 | ch, p, 0]), 0))
    return ev


def smf(fmt, tracks, name):
    hdr = b'MThd' + struct.pack('>IHHH', 6, fmt, len(tracks), DIV)
    junk = b'XFIH' + struct.pack('>I', 4) + b'abcd'     # fremder Block
    with open(os.path.join(out, name), 'wb') as f:
        f.write(hdr + junk + b''.join(tracks))


# A: Format 0, F-Dur, 3/4, Auftakt (Viertel), Liedtext, ungenaue Zeiten
mel = [(0, 1, 60),                                   # Auftakt c'
       (1, 1, 65), (2, 1, 67), (3, 1, 69),           # f g a
       (4, 2, 70), (6, 1, 69),                       # b (halbe) a
       (7, 1, 67), (8, 0.5, 65), (8.5, 0.5, 67), (9, 1, 69),
       (10, 3, 65)]                                  # f (punktierte halbe)
syl = ['Al-', 'le ', 'mei-', 'ne ', 'Ent-', 'chen ', 'schwim-', 'men ', 'auf ', 'dem ', 'See']
ev = [meta(0, 0x03, b'Testlied A'), meta(0, 0x02, b'(c) 2026 Test'),
      meta(0, 0x51, struct.pack('>I', 500000)[1:]),  # 120 je Viertel
      meta(0, 0x58, bytes([3, 2, 24, 8])), meta(0, 0x59, bytes([0xff, 0])),
      (0, bytes([0xc0, 0]), -1)]
ev += notes(mel, 0, jitter=True)
for (s, d, p), w in zip(mel, syl):
    ev.append(meta(int(s * DIV), 0x05, w.encode('latin-1')))
smf(0, [track(ev)], 'MI_A.MID')

# B: eine Klavierspur mit grossem Umfang (rechte und linke Hand)
pno = []
for bar in range(4):
    for k, p in enumerate([72, 76, 79, 76]):
        pno.append((bar * 4 + k, 1, p))
    pno.append((bar * 4, 2, 48))
    pno.append((bar * 4, 2, 55))
    pno.append((bar * 4 + 2, 2, 43))
t0 = [meta(0, 0x51, struct.pack('>I', 600000)[1:]), meta(0, 0x58, bytes([4, 2, 24, 8]))]
smf(1, [track(t0), track(notes(pno, 0))], 'MI_B.MID')

# C: sechs Stimmen und Schlagzeug -> 4 Stimmen
tr = [track([meta(0, 0x51, struct.pack('>I', 500000)[1:])])]
for v in range(6):
    n = 8 - v                                       # Stimme v hat 8-v Noten
    tr.append(track(notes([(i, 1, 60 + v * 3) for i in range(n)], v)))
tr.append(track(notes([(i, 0.5, 36) for i in range(16)], 9)))
smf(1, tr, 'MI_C.MID')

# D: Karaoke: Text (FF 01) in einer eigenen Spur ohne Toene
kmel = [(0, 1, 67), (1, 1, 64), (2, 2, 64), (4, 1, 65), (5, 1, 62), (6, 2, 62)]
kt = [meta(0, 0x01, b'@KMIDI KARAOKE FILE'), meta(0, 0x01, b'@TKuckuck')]
for (s, d, p), w in zip(kmel, ['/Kuk', 'kuck, ', 'kuk', 'kuck ', 'ruft\'s ', 'aus']):
    kt.append(meta(int(s * DIV), 0x01, w.encode('latin-1')))
smf(1, [track([meta(0, 0x51, struct.pack('>I', 500000)[1:])]), track(notes(kmel, 0)), track(kt)],
    'MI_D.MID')

# E: kaputt
with open(os.path.join(out, 'MI_E.MID'), 'wb') as f:
    f.write(b'MThd\x00\x00\x00\x06\x00\x01\x00\x01\x80\x00')   # SMPTE, keine Spur
print('MIDI-Testdateien geschrieben')

# F: lang und "eingespielt": Triolen, Legato-Ueberlappung, Pedal, Pitch-Bend
import random
random.seed(7)
ev = [meta(0, 0x51, struct.pack('>I', 450000)[1:]), meta(0, 0x58, bytes([6, 3, 24, 8]))]
t = 0
for i in range(2600):
    d = random.choice([160, 160, 160, 240, 480, 320, 120])        # Triolen-Achtel = 160
    p = random.choice([60, 62, 64, 65, 67, 69, 71, 72, 74]) + random.choice([0, 0, -12, 12])
    a = t + random.randint(-15, 15)
    ev.append((max(a, 0), bytes([0x90, p, 70]), 1))
    ev.append((a + d + 40, bytes([0x80, p, 0]), 0))            # Legato: ueberlappt
    if i % 16 == 0:
        ev.append((max(a, 0), bytes([0xb0, 64, 127]), 2))       # Pedal
        ev.append((max(a, 0), bytes([0xe0, 0, 64]), 2))         # Pitch-Bend
    t += d
smf(0, [track(ev)], 'MI_F.MID')
