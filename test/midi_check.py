#!/usr/bin/env python3
"""Prueft die MIDI-Datei, die der Pruefstand geschrieben hat (out/MENUETT.MID):
Format 1, 480 Ticks je Viertel, Tempo, Takt- und Tonart, je Notenzeile eine
Spur mit Programmwechsel, Toene und Dauern wie in der Partitur."""
import sys, mido

m = mido.MidiFile('out/MENUETT.MID')
err = 0


def check(c, msg):
    global err
    if not c:
        err += 1
        print('FEHLER:', msg)


check(m.type == 1, 'Format %d statt 1' % m.type)
check(m.ticks_per_beat == 480, 'Aufloesung %d' % m.ticks_per_beat)
check(len(m.tracks) == 3, '%d Spuren statt 3' % len(m.tracks))
meta = {x.type: x for x in m.tracks[0] if x.is_meta}
check(round(mido.tempo2bpm(meta['set_tempo'].tempo)) == 100, 'Tempo')
check(meta['time_signature'].numerator == 3 and meta['time_signature'].denominator == 4, 'Takt')
check(meta['key_signature'].key == 'G', 'Tonart %s' % meta['key_signature'].key)
check(meta['track_name'].name == 'Menuett in G', 'Titel')
names = 'c cis d dis e f fis g gis a ais h'.split()
for i, tr in enumerate(m.tracks[1:]):
    t = 0
    on = {}
    notes = []
    for x in tr:
        t += x.time
        if x.type == 'note_on' and x.velocity:
            on[x.note] = t
        elif x.type in ('note_off', 'note_on'):
            st = on.pop(x.note)
            notes.append((st, x.note, t - st))
        elif x.type == 'program_change':
            check(x.channel == i, 'Kanal Spur %d' % (i + 1))
    check(not on, 'Spur %d: Toene ohne Ende %s' % (i + 1, on))
    notes.sort()
    print('Spur %d: %d Toene; Anfang (Ton/Sechzehntel):' % (i + 1, len(notes)),
          ' '.join('%s%d/%d' % (names[n % 12], n // 12 - 1, d // 120) for s, n, d in notes[:9]))
    if i == 0:
        first = [n for s, n, d in notes[:6]]
        check(first == [74, 67, 69, 71, 72, 74], 'Oberstimme beginnt falsch: %s' % first)
        fis = [n for s, n, d in notes if n % 12 == 6]
        check(fis and all(n % 12 == 6 for n in fis), 'fis aus der Tonart fehlt')
        total = notes[-1][0] + notes[-1][2]
        check(total == 8 * 3 * 480, 'Oberstimme: Laenge %d statt 8 Takte' % total)
print('MIDI in Ordnung' if not err else 'MIDI: %d Fehler' % err)
sys.exit(1 if err else 0)
