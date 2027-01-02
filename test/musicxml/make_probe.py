#!/usr/bin/env python3
"""Schreibt die Probedatei fuer den MusicXML-Import (nxml.goc): PROBE.XML
und gepackt PROBE.MXL. In wenigen Takten kommt alles vor, was der Import
kann; die Erwartungen stehen in main.c, Abschnitt MusicXML.
2027 (c) Johannes Moeller, Syhra - SPDX-License-Identifier: Apache-2.0"""
import os, sys, zipfile
ziel = sys.argv[1] if len(sys.argv) > 1 else 'out'
DIV = 12        # Dauern je Viertel
WERT = {48: 'whole', 24: 'half', 12: 'quarter', 6: 'eighth', 3: '16th'}


def note(ton, dauer, mehr='', stimme=1, zeile=None, akkord=False, zeichen='', silben=(), dot=False, wert=None):
    """ton: "C4", "F#4", "-" = Pause; Inhalt in der Folge, die MusicXML verlangt"""
    s = '<note>' + ('<chord/>' if akkord else '')
    if ton == '-':
        s += '<rest/>'
    else:
        alter = {'#': '<alter>1</alter>', 'b': '<alter>-1</alter>'}.get(ton[1], '')
        s += '<pitch><step>%s</step>%s<octave>%s</octave></pitch>' % (ton[0], alter, ton[-1])
    s += '<duration>%d</duration>' % dauer
    s += '<tie type="start"/>' if 'tied type="start"' in zeichen else ''
    s += '<voice>%d</voice><type>%s</type>' % (stimme, wert or WERT[dauer * 2 // 3 if dot else dauer])
    s += ('<dot/>' if dot else '') + mehr
    s += '<staff>%d</staff>' % zeile if zeile else ''
    s += '<notations>%s</notations>' % zeichen if zeichen else ''
    for nr, art, text in silben:
        s += '<lyric number="%d"><syllabic>%s</syllabic><text>%s</text></lyric>' % (nr, art, text)
    return s + '</note>\n'


TRI = '<time-modification><actual-notes>3</actual-notes><normal-notes>2</normal-notes></time-modification>'
laut = lambda z: '<direction><direction-type>%s</direction-type></direction>\n' % z
akk = lambda ton, art, text='', bass='': ('<harmony><root><root-step>%s</root-step></root><kind%s>%s</kind>%s</harmony>\n'
                                          % (ton, ' text="%s"' % text if text else '', art, bass))
zurueck = lambda n: '<backup><duration>%d</duration></backup>\n' % n

# Stimme: Klarinette in B, geschrieben in A-Dur, klingt in G-Dur
p1 = ['<measure number="0" implicit="yes"><attributes><divisions>12</divisions><key><fifths>3</fifths></key>'
      '<time><beats>4</beats><beat-type>4</beat-type></time><clef><sign>G</sign><line>2</line></clef>'
      '<transpose><diatonic>-1</diatonic><chromatic>-2</chromatic></transpose></attributes>\n'
      '<direction><direction-type><metronome><beat-unit>quarter</beat-unit><per-minute>84</per-minute></metronome>'
      '</direction-type><sound tempo="84"/></direction>\n' +
      note('E4', 12, silben=[(1, 'single', 'Der'), (2, 'single', 'Seht')]) + '</measure>\n',
      '<measure number="1"><barline location="left"><repeat direction="forward"/></barline>\n' +
      akk('A', 'major') + laut('<dynamics><mf/></dynamics>') +
      note('A4', 12, zeichen='<slur type="start" number="1"/>', silben=[(1, 'begin', 'M&#246;n'), (2, 'single', 'ihr')]) +
      note('B4', 12, zeichen='<slur type="stop" number="1"/>', silben=[(1, 'end', 'che'), (2, 'single', 'den')]) +
      akk('B', 'minor-seventh') + note('C#5', 24, silben=[(1, 'single', 'ist'), (2, 'single', 'Mond')]) + '</measure>\n',
      '<measure number="2"><barline location="left"><ending number="1" type="start"/></barline>\n' +
      laut('<wedge type="crescendo"/>') + ''.join(note(t, 4, TRI, wert='eighth') for t in ('D5', 'C#5', 'B4')) +
      laut('<wedge type="stop"/>') + note('A4', 18, dot=True, zeichen='<articulations><staccato/><accent/></articulations>') +
      note('G#4', 6) + note('A4', 12, zeichen='<tied type="start"/>') +
      '<barline location="right"><ending number="1" type="stop"/><repeat direction="backward"/></barline></measure>\n',
      '<measure number="3"><barline location="left"><ending number="2" type="start"/></barline>\n' +
      '<note><grace/><pitch><step>B</step><octave>4</octave></pitch><voice>1</voice><type>eighth</type></note>\n' +
      # Akkordwechsel, waehrend die Note gehalten wird
      akk('D', 'major', bass='<offset>24</offset>') +
      note('A4', 48, zeichen='<fermata/>') + akk('E', 'dominant', bass='<bass><bass-step>G</bass-step><bass-alter>1</bass-alter></bass>') +
      '<barline location="right"><ending number="2" type="stop"/></barline></measure>\n',
      # zweite Haelfte: 3/4 und F-Dur (geschrieben G-Dur)
      '<measure number="4"><attributes><key><fifths>1</fifths></key><time><beats>3</beats><beat-type>4</beat-type></time>'
      '</attributes>\n' + note('G4', 36, dot=True) + '<direction><direction-type><words>Fine</words></direction-type>'
      '<sound fine="yes"/></direction></measure>\n']
# Klavier: zwei Zeilen, rechts zwei Stimmen
p2 = ['<measure number="0" implicit="yes"><attributes><divisions>12</divisions><key><fifths>1</fifths></key>'
      '<time><beats>4</beats><beat-type>4</beat-type></time><staves>2</staves>'
      '<clef number="1"><sign>G</sign><line>2</line></clef><clef number="2"><sign>F</sign><line>4</line></clef></attributes>\n' +
      note('-', 12, zeile=1) + zurueck(12) + note('-', 12, stimme=5, zeile=2) + '</measure>\n',
      '<measure number="1">' + note('D5', 24, zeile=1) + note('G4', 24, zeile=1) + zurueck(48) +
      note('B4', 48, stimme=2, zeile=1) + zurueck(48) +
      note('G2', 48, stimme=5, zeile=2) + note('D3', 48, stimme=5, zeile=2, akkord=True) + note('B2', 48, stimme=5, zeile=2, akkord=True) +
      '</measure>\n',
      '<measure number="2">' + note('E5', 48, zeile=1) + zurueck(48) + '<forward><duration>24</duration></forward>\n' +
      note('C5', 24, stimme=2, zeile=1) + zurueck(48) + note('C3', 42, stimme=5, zeile=2, wert='half', mehr='<dot/><dot/>') +
      note('D3', 6, stimme=5, zeile=2) + '</measure>\n',
      '<measure number="3">' + note('D5', 48, zeile=1) + zurueck(48) + note('G2', 48, stimme=5, zeile=2) + '</measure>\n',
      '<measure number="4"><attributes><key><fifths>-1</fifths></key><time><beats>3</beats><beat-type>4</beat-type></time>'
      '</attributes>' + note('F4', 36, zeile=1, dot=True) + zurueck(36) + note('F2', 36, stimme=5, zeile=2, dot=True) + '</measure>\n']
xml = ('<?xml version="1.0" encoding="UTF-8"?>\n<!DOCTYPE score-partwise PUBLIC "-//Recordare//DTD MusicXML 3.1 Partwise//EN" '
       '"http://www.musicxml.org/dtds/partwise.dtd">\n<!-- Probe fuer Notensatz --><score-partwise version="3.1">\n'
       '<work><work-title>Die Probe</work-title></work><identification><creator type="composer">J. M&#xf6;ller</creator>'
       '<creator type="lyricist">Volksgut &amp; mehr</creator><rights>gemeinfrei</rights></identification>\n'
       '<part-list><score-part id="P1"><part-name>Klarinette in B</part-name></score-part>'
       '<score-part id="P2"><part-name>Klavier</part-name><midi-instrument id="P2-I1"><midi-program>1</midi-program>'
       '</midi-instrument></score-part></part-list>\n<part id="P1">\n%s</part>\n<part id="P2">\n%s</part>\n</score-partwise>\n'
       % (''.join(p1), ''.join(p2)))
open(os.path.join(ziel, 'PROBE.XML'), 'w', encoding='utf-8').write(xml)
open(os.path.join(ziel, 'PROBE16.XML'), 'w', encoding='utf-16').write(xml.replace('UTF-8', 'UTF-16'))
with zipfile.ZipFile(os.path.join(ziel, 'PROBE.MXL'), 'w', zipfile.ZIP_DEFLATED) as z:
    z.writestr('META-INF/container.xml', '<container><rootfiles><rootfile full-path="probe.xml"/></rootfiles></container>')
    z.writestr('probe.xml', xml)
with zipfile.ZipFile(os.path.join(ziel, 'PROBE0.MXL'), 'w', zipfile.ZIP_STORED) as z:
    z.writestr('probe.xml', xml)
# abgeschnitten: darf nicht abstuerzen
open(os.path.join(ziel, 'PROBEX.MXL'), 'wb').write(open(os.path.join(ziel, 'PROBE.MXL'), 'rb').read()[:900])
