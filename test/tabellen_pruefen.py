#!/usr/bin/env python3
"""Prueft die Tabellen in eigenen Ressourcen (IN_DATA, siehe ntypes.goh).

Ihr Zeiger ist virtuell und gilt erst nach MemLockFixedOrMovable(). Der
Pruefstand auf dem PC merkt einen vergessenen Aufruf nicht, denn dort sind
es gewoehnliche Felder. In 2.3.1 und 2.4 wurde so die Tonhoehen-Tabelle
ungesperrt gelesen: Statt Musik kam nur Knistern (Johannes, 27.12.2026).
2026 (c) Johannes Moeller, Syhra - SPDX-License-Identifier: Apache-2.0
"""
import os, re, sys
src = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Notensatz')
text = {}
for d, _, fs in os.walk(src):
    for f in fs:
        if f.endswith(('.goc', '.goh')):
            s = open(os.path.join(d, f), encoding='latin-1').read()
            text[f] = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), s, flags=re.S)
names = {n for s in text.values() for n in re.findall(r'IN_DATA\("\w+"\)\s+(\w+)\s*\[', s)}
# erlaubt: sperren/freigeben, oder an Glyph()/ClefGlyph(), die selbst sperren
# (nur der blosse Name: bei tab[i] rechnet der Watcom-Compiler falsch)
ok = r'(?:Mem(?:Unl|L)ockFixedOrMovable\(\(void \*\) |\btab = |\bClefGlyph\()%s\b(?!\s*\[)'
bad = 0
for f, s in sorted(text.items()):
    for i, line in enumerate(s.split('\n'), 1):
        for n in names:
            uses = len(re.findall(r'\b%s\b' % n, line))
            if uses and 'IN_DATA(' not in line and len(re.findall(ok % n, line)) != uses:
                print('FEHLER: %s:%d: %s ohne Sperre benutzt: %s' % (f, i, n, line.strip()))
                bad += 1
print('Tabellen: %d in eigenen Ressourcen, %d Fehler' % (len(names), bad))
sys.exit(1 if bad else 0)
