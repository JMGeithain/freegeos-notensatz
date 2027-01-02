#!/usr/bin/env python3
"""Prueft den Umgang mit den Tabellen, die als @chunk in einer Resource
stehen (kdata.goh, nglyph.goh, kxml.goh).

1. Kein __based/IN_DATA und kein MemLockFixedOrMovable mehr: In 2.3.1 und
   2.4 wurde so die Tonhoehen-Tabelle ohne Lock gelesen, statt Musik kam nur
   Knistern (Johannes, 27.12.2026).
2. Eine Tabelle wird nur ueber ihren optr (@Name) angesprochen.
Ob vor LMemDeref() ein MemLock() steht, prueft der Pruefstand (mock.h).
2026 (c) Johannes Moeller, Syhra - SPDX-License-Identifier: Apache-2.0
"""
import os, re, sys
src = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Notensat')
text = {}
for d, _, fs in os.walk(src):
    for f in fs:
        if f.endswith(('.goc', '.goh')):
            s = open(os.path.join(d, f), encoding='latin-1').read()
            text[f] = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), s, flags=re.S)
names = {n for f in ('kdata.goh', 'nglyph.goh', 'kxml.goh')
         for n in re.findall(r'^@chunk \w+ (\w+)\[\]', text[f], flags=re.M)}
bad = 0
for f, s in sorted(text.items()):
    for i, line in enumerate(s.split('\n'), 1):
        wrong = re.search(r'IN_DATA|__based|FixedOrMovable', line)
        if not line.startswith(('@chunk', '@extern chunk')):
            wrong = wrong or any(re.search(r'(?<!@)\b%s\b' % n, line) for n in names)
        if wrong:
            print('%s:%d: %s' % (f, i, line.strip()))
            bad += 1
print('Tabellen: %d Chunks, %d Fehler' % (len(names), bad))
sys.exit(1 if bad else 0)
