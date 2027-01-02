#!/usr/bin/env python3
"""Schreibt die Probedatei fuer den Capella-Import (ncapx.goc): PROBE.CAP
(eine capx-Datei). In wenigen Takten kommt alles vor, was der Import kann;
die Erwartungen stehen in main.c, Abschnitt Capella.
2027 (c) Johannes Moeller, Syhra - SPDX-License-Identifier: Apache-2.0"""
import os, sys, zipfile
ziel = sys.argv[1] if len(sys.argv) > 1 else 'out'


def zeichen(*objekte):
    return '<drawObjects>%s</drawObjects>' % ''.join('<drawObj>%s</drawObj>' % o for o in objekte) if objekte else ''


def text(t, schrift='Times New Roman', hoehe=12, align='', y=-3):
    return ('<text x="0" y="%s"%s><font face="%s" height="%d" charSet="1"/><content>%s</content></text>'
            % (y, ' align="%s"' % align if align else '', schrift, hoehe, t))


def dauer(d, innen=''):
    base, punkte = d.rstrip('.'), d.count('.')
    return '<duration base="%s"%s%s' % (base, ' dots="%d"' % punkte if punkte else '', '>%s</duration>' % innen if innen else '/>')


def note(toene, d, *objekte, silben=(), innen='', vor='', bogen=''):
    """toene: "C5" oder "B4b F5#"; bogen: Haltebogen an allen Toenen"""
    k = ''
    for t in toene.split():
        alter = {'#': 1, 'b': -1}.get(t[2:], 0)
        k += '<head pitch="%s">%s%s</head>' % (t[:2], '<alter step="%d"/>' % alter if alter else '', bogen)
    lied = ''.join('<verse i="%d"%s>%s</verse>' % (i, ' hyphen="true"' if s.endswith('-') else '', s.rstrip('-')) for i, s in enumerate(silben) if s)
    return ('<chord>%s%s%s%s<heads>%s</heads></chord>\n'
            % (dauer(d, innen), vor, '<lyric>%s</lyric>' % lied if lied else '', zeichen(*objekte), k))


def pause(d, innen=''):
    return '<rest>%s</rest>\n' % dauer(d, innen)


def zeile(layout, *stimmen):
    return ('<staff layout="%s" defaultTime="4/4"><voices>%s</voices></staff>\n'
            % (layout, ''.join('<voice><noteObjects>\n%s</noteObjects></voice>' % s for s in stimmen)))


TRI = '<tuplet count="3"/>'
capella = lambda c: text(c, 'capella3', 18)
basis = lambda n: '<basic noteRange="%d"/>' % n
kopf = '<clefSign clef="%s"/><keySign fifths="%d"/><timeSign time="4/4"/>\n'
# Klarinette in B, geschrieben in A-Dur; Auftakt 1/4, 1. und 2. Schluss
s1 = (zeile('Klarinette', kopf % ('treble', 3) +
            note('E5', '1/4', silben=('Der', 'Seht')) + '<barline/>\n' + '<barline type="repBegin"/>' +
            note('A5', '1/4', text('A'), capella('j'), '<slur/>' + basis(1), silben=('M\u00f6n-', 'ihr')) + note('B5', '1/4', silben=('che', 'den')) +
            note('C6#', '1/2', text('F#m7'), silben=('ist', 'Mond')) +
            note('D6', '1/8', '<volta x1="0" x2="9" y="-5" firstNumber="1"/>', '<wedge/>' + basis(3), '<bracket number="3"/>' + basis(2), innen=TRI) +
            note('C6#', '1/8', innen=TRI) + note('B5', '1/8', innen=TRI) +
            note('A5', '1/4.', vor='<articulation type="staccato normalAccent"/>') + note('G5#', '1/8') +
            note('A5', '1/4', bogen='<tie begin="true"/>') + '<barline type="repEnd"/>') +
      zeile('Klavier rechts', kopf % ('treble', 1) + pause('1/4') + '<barline/>' + note('D6', '1/2') + note('G5', '1/2') + note('E6', '1/1'),
            pause('1/4') + '<barline/>' + note('B5', '1/1') + '<rest>%s<display invisible="true"/></rest>' % dauer('1/2') + note('C6', '1/2')) +
      zeile('Klavier links', kopf % ('bass', 1) + pause('1/4') + '<barline/>' + note('G3 D4 B3', '1/1') + note('C4', '1/2..') + note('D4', '1/8')))
# zweites System: Schluessel und Tonart stehen wieder da; dann 3/4 und F-Dur
s2 = (zeile('Klarinette', '<clefSign clef="treble"/><keySign fifths="3"/>' +
            '<chord><duration base="1/8" noDuration="true"/><heads><head pitch="B5"/></heads></chord>' +
            note('A5', '1/1', '<volta x1="0" x2="9" y="-5" firstNumber="2"/>', capella('u'), bogen='<tie end="true"/>') +
            '<keySign fifths="1"/><timeSign time="3/4"/>' + note('G5', '1/2.', text('Fine')) + '<barline type="end"/>') +
      zeile('Klavier rechts', '<clefSign clef="treble"/><keySign fifths="1"/>' + note('D6', '1/1') + '<keySign fifths="-1"/><timeSign time="3/4"/>' + note('F5', '1/2.')) +
      zeile('Klavier links', '<clefSign clef="bass"/><keySign fifths="1"/>' + pause('1') + '<keySign fifths="-1"/><timeSign time="3/4"/>' + note('F3', '1/2.')))
layout = ''.join('<staffLayout description="%s"><notation defaultClef="%s"/><sound instr="%d" volume="80"%s/></staffLayout>\n' % l for l in (
    ('Klarinette', 'treble', 0, ' transpose="-2"'), ('Klavier rechts', 'treble', 0, ''), ('Klavier links', 'bass', 0, '')))
xml = ('<?xml version="1.0" encoding="utf-8"?>\n<score xmlns="http://www.capella.de/CapXML/2.0">\n<info><encodingSoftware>Probe</encodingSoftware></info>\n'
       '<layout><staves>%s</staves></layout>\n<gallery><drawObj name="x">%s</drawObj></gallery>\n<pageObjects><drawObj>%s</drawObj><drawObj>%s</drawObj></pageObjects>\n'
       '<systems><system tempo="84"><staves>%s</staves></system>\n<system><staves>%s</staves></system></systems>\n</score>\n'
       % (layout, text('Galerie'), text('Die Probe', hoehe=20), text('J. M\u00f6ller', align='right'), s1, s2))
with zipfile.ZipFile(os.path.join(ziel, 'PROBE.CAP'), 'w', zipfile.ZIP_DEFLATED) as z:
    z.writestr('score.xml', '\ufeff' + xml)
open(os.path.join(ziel, 'ALT.CAP'), 'wb').write(b'cap3-v:' + bytes(range(200)))      # alte Capella-Datei
