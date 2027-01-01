#!/usr/bin/env python3
"""Ist die Uebersetzung vollstaendig? Vergleicht die englischen Texte im
Quelltext mit denen in Trans/german/NOTENSAT.TXT (Textexport aus ResEdit).
Meldet neue und geaenderte Texte und falsche Zahlen von |-Zeichen."""
import glob, os, re, sys
here = os.path.dirname(os.path.abspath(__file__))
src = os.path.join(here, '..', 'Notensat')
STRING = r'((?:"(?:[^"\\]|\\.)*"\s*)+)'
# GEOS-Zeichen, die in englischen Texten vorkommen: oe, Copyright
GEOS = {0o232: '\u00f6', 0o251: '\u00a9', 1: '@1'}


def value(literal):
    text = ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', literal))
    return re.sub(r'\\([0-7]{1,3}|.)', lambda m: GEOS[int(m[1], 8)] if m[1][0].isdigit() else m[1], text)


source = {}
for name in glob.glob(os.path.join(src, '*', '*.go[ch]')):
    text = re.sub(r'/\*.*?\*/', '', open(name, encoding='latin-1').read(), flags=re.S)
    obj = None
    for m in re.finditer(r'@object \w+ (\w+)|@chunk char (\w+)\[\]\s*=\s*' + STRING
                         + r'|(GI_visMoniker|GTXI_text|GDCI_noNameText)\s*=\s*(?:(?:\'.\'|@VMO_\w+),\s*)?' + STRING, text):
        if m[1]:
            obj = m[1]
        elif m[2]:
            source[m[2]] = value(m[3])
        else:
            source['_%s_%s' % (m[4], obj)] = value(m[5])

german = open(os.path.join(here, '..', 'Trans', 'german', 'NOTENSAT.TXT'), encoding='cp850', newline='').read()
known, errors = {}, 0
for m in re.finditer(r'\[chunk     \] (\S+)\r\n\[original  \] \{(.*?)\}\r\n\[localize.*?\[translated\] \{(.*?)\}\r\n\[mnemonic',
                     german, re.S):
    known[m[1]] = m[2]
    if m[2].count('|') != m[3].count('|'):
        print('Zahl der | falsch:', m[1])
        errors += 1
for name, text in sorted(source.items()):
    # das Copyright-Zeichen gibt es nicht in jeder Codepage
    if known.get(name, '').replace('\u00a9', 'c') != text.replace('\u00a9', 'c'):
        print('neu oder geaendert:', name, repr(text), '- uebersetzt war', repr(known.get(name)))
        errors += 1
print('Uebersetzung: %d Texte, %d Fehler' % (len(source), errors))
sys.exit(1 if errors else 0)
