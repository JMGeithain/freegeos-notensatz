#!/usr/bin/env python3
"""Macht aus Notensatz/notensat.goc (mit nsound, nlayout, ndraw, nfile)
reines C fuer den Pruefstand (gcc). Die GEOS-Teile (Objekte, Klassen,
Nachrichten) werden ersetzt: Methoden werden zu C-Funktionen
"Klasse_NACHRICHT", Aufrufe an Oberflaechenobjekte zu mock_noop()."""
import re, os
here = os.path.dirname(os.path.abspath(__file__))
src = os.path.join(here, '..', 'Notensatz')


def load(name):
    return open(os.path.join(src, name), encoding='latin-1').read()


s = load('notensat.goc')
for part in ('nsound.goh', 'nlayout.goh', 'ndraw.goh', 'ngfx.goh', 'nfile.goh', 'nclip.goh'):
    s = s.replace('@include "%s"' % part, load(part))

# Der GCC-Pruefstand verarbeitet die deutsche Fassung. GOC-Sprachbloecke
# (@ifdef NS_LANG_EN ... @else ... @endif) werden deshalb ausgewertet:
# englischer Zweig entfernen, deutschen Zweig behalten. Ein kleiner
# Stack beruecksichtigt auch verschachtelte GOC-Bedingungen.
def keep_german(source):
    result = []
    stack = []
    for line in source.splitlines(keepends=True):
        directive = line.strip()
        if directive.startswith('@ifdef ') or directive.startswith('@ifndef '):
            stack.append({
                'target': directive == '@ifdef NS_LANG_EN',
                'keep': directive != '@ifdef NS_LANG_EN',
                'seen_else': False,
            })
            if not any(frame['target'] for frame in stack[:-1]) and stack[-1]['target']:
                continue
            if all(frame['keep'] for frame in stack[:-1]) and stack[-1]['keep']:
                result.append(line)
            continue
        if directive == '@else' and stack:
            frame = stack[-1]
            if frame['target']:
                frame['seen_else'] = True
                frame['keep'] = True
                continue
            if all(item['keep'] for item in stack):
                result.append(line)
            continue
        if directive == '@endif' and stack:
            frame = stack.pop()
            if frame['target']:
                continue
            if all(item['keep'] for item in stack):
                result.append(line)
            continue
        if all(frame['keep'] for frame in stack):
            result.append(line)
    if any(frame['target'] for frame in stack):
        raise ValueError('Nicht abgeschlossener NS_LANG_EN-Sprachblock')
    return ''.join(result)


s = keep_german(s)

# GOC-Makrodefinitionen dienen den UI-/Moniker-Ressourcen. Diese werden im
# GCC-Harness nicht kompiliert; ihre Direktiven muessen daher entfernt werden.
s = re.sub(r'^@define[^\\n]*\\n', '', s, flags=re.M)

chunks = re.findall(r'@chunk char (\w+)\[\]\s*=\s*((?:"(?:[^"\\]|\\.)*"\s*)+);', s)
s = re.sub(r'^@include <[^>]*>\n', '', s, flags=re.M)
s = re.sub(r'^#include <[^>]*>\n', '', s, flags=re.M)
s = s.replace('@include "kdata.goh"', '#include "../Notensatz/kdata.goh"')
s = s.replace('@include "nglyph.goh"', '#include "../Notensatz/nglyph.goh"')
s = re.sub(r'^@class .*?^@endc;\n', '', s, flags=re.M | re.S)
s = re.sub(r'^@classdecl .*\n', '', s, flags=re.M)
s = re.sub(r'^@start (\w+).*?^@end \1;\n', '', s, flags=re.M | re.S)
# Drucken wird ueber DrawPage(…, FALSE) direkt geprueft
s = re.sub(r'^@method NContentClass, MSG_PRINT_\w+\n\{.*?^\}\n', '', s, flags=re.M | re.S)

MOUSE = 'void %s(sword xPosition, sword yPosition, word inputState, MouseReturnParams *retVal)'
KBD = 'void %s(word character, word flags, word state)'
sig = {
    'MSG_VIS_DRAW': 'void %s(GStateHandle gstate)',
    'MSG_VIS_RECALC_SIZE': 'dword %s(void)',
    'MSG_NP_NOTE': 'void %s(word note, word vel)',
    'MSG_NP_SET_INSTR': 'void %s(word instr)',
    'MSG_NP_OPEN_SELECTED': 'void %s(word entryNum, word entryFlags)',
    'MSG_NP_NOTIFY': 'void %s(optr text)',
    'MSG_NC_SET_DOT': 'void %s(word selectedBooleans)',
    'MSG_NC_SET_OPTIONS': 'void %s(word selectedBooleans)',
    'MSG_NC_IS_MODIFIED': 'Boolean %s(void)',
    'MSG_NC_WRITE_FILE': 'Boolean %s(FileHandle fh)',
    'MSG_NC_READ_FILE': 'word %s(FileHandle fh)',
    'MSG_NC_WRITE_MIDI': 'Boolean %s(FileHandle fh)',
    'MSG_NC_KEY': 'void %s(word character, word flags)',
    'MSG_META_KBD_CHAR': KBD,
    'MSG_META_START_SELECT': MOUSE,
    'MSG_META_PTR': MOUSE,
    'MSG_NC_G_LINEW': 'void %s(word selection)',
    'MSG_NC_G_DASH': 'void %s(word selection)',
    'MSG_NC_G_LINECOL': 'void %s(word selection)',
    'MSG_NC_G_FILLCOL': 'void %s(word selection)',
    'MSG_NC_G_PAT': 'void %s(word selection)',
    'MSG_NC_G_ARROWS': 'void %s(word selection)',
    'MSG_META_END_SELECT': MOUSE,
    'MSG_GEN_PROCESS_CLOSE_APPLICATION': 'word %s(void)',
    'MSG_NC_SET_TITLE_BAR': 'void %s(void)',
    'MSG_NC_SET_ZOOM': 'void %s(word selection, word num, word flags)',
    'MSG_NC_SET_STYLE': 'void %s(word selectedBooleans)',
    'MSG_VIS_TEXT_SET_FONT_ID': 'void %s(FontID fid, dword rangeEnd, dword rangeStart)',
    'MSG_VIS_TEXT_SET_POINT_SIZE': 'void %s(WWFixed pointSize, dword rangeEnd, dword rangeStart)',
    'MSG_VIS_TEXT_SET_TEXT_STYLE': 'void %s(word extBitsToClear, word extBitsToSet, TextStyle styleBitsToClear, TextStyle styleBitsToSet, dword rangeEnd, dword rangeStart)',
    'MSG_META_DOC_OUTPUT_INITIALIZE_DOCUMENT_FILE': 'Boolean %s(optr document, FileHandle file)',
    'MSG_NC_DOC_PACK': 'MemHandle %s(void)',
    'MSG_NC_DOC_UNPACK': 'Boolean %s(MemHandle h)',
    'MSG_NC_IMPORT_FILE': 'word %s(FileHandle fh)',
    'MSG_GEN_PROCESS_INSTALL_TOKEN': 'void %s(void)',
    'MSG_META_COLORED_OBJECT_SET_COLOR': 'void %s(ColorQuad colorQuad)',
    'MSG_META_COLORED_OBJECT_SET_DRAW_MASK': 'void %s(word drawMask)',
    'MSG_GEN_CONTROL_GET_INFO': 'void %s(GenControlBuildInfo *info)',
    'MSG_PROCESS_CREATE_UI_THREAD': 'Boolean %s(void *newThread, void *cls, word stackSize)',
}


def meth(m):
    cls, msg = m.group(1), m.group(2)
    name = cls + '_' + msg
    if msg in sig:
        return sig[msg] % name
    if msg.startswith('MSG_META_DOC_OUTPUT_'):
        return 'void %s(optr document, FileHandle file)' % name
    if msg.startswith('MSG_NC_SET') or msg.startswith('MSG_NP_SET'):
        return 'void %s(word selection)' % name
    return 'void %s(void)' % name


protos = []
for m in re.finditer(r'^@method (\w+), (\w+)', s, flags=re.M):
    protos.append(meth(m) + ';')
s = re.sub(r'^@method (\w+), (\w+)', meth, s, flags=re.M)

rep = {
    '@call o::MSG_VIS_TEXT_REPLACE_ALL_PTR(t, len)': 'mock_clip_set(t, len)',
    '(word) @call o::MSG_VIS_TEXT_GET_TEXT_SIZE()': 'mock_clip_len()',
    '@call o::MSG_VIS_TEXT_GET_ALL_BLOCK(0)': 'mock_clip_block()',
    'ev = @record null::MSG_META_NOTIFY_WITH_DATA_BLOCK(MANUFACTURER_ID_GEOWORKS, type, h);': 'mock_notify(type, h); ev = 0;',
    '@call NScore::MSG_VIS_VUP_CREATE_GSTATE()': 'mock_create_gstate()',
    '@call NOpenSel::MSG_GEN_FILE_SELECTOR_GET_SELECTION(fsName)': 'mock_getsel(fsName)',
    '@call text::MSG_VIS_TEXT_GET_ALL_PTR(fsName)': 'mock_gettext(fsName)',
    '@NContent, 1, MSG_NC_TICK': '0, 1, MSG_NC_TICK',
    '@NContent, 24,': '0, 24,',
}
for a, b in rep.items():
    s = s.replace(a, b)
s = re.sub(r'^@prototype.*$', '', s, flags=re.M)
s = re.sub(r'@(call|send) \{\w+\} ', r'@\1 ', s)   # Aufruf-Muster {PROTO}
s = re.sub(r'@(?:send|call) process::(MSG_NP_\w+)\(', r'NProcessClass_\1(', s)
s = re.sub(r'@(?:send|call) NContent::(MSG_NC_\w+)\(', r'NContentClass_\1(', s)
s = re.sub(r'@send curDoc::MSG_GEN_DOCUMENT_MARK_DIRTY\(\)', 'mockDirty++', s)
s = re.sub(r'@send self::(MSG_NP_\w+)\(', r'NProcessClass_\1(', s)
s = re.sub(r'@send self::(MSG_NC_\w+)\(', r'NContentClass_\1(', s)
s = re.sub(r'@send gfxObj\[i\]::MSG_\w+\([^)]*\)', 'mock_noop()', s)
s = re.sub(r'@(?:call|send)\s+\w+::MSG_\w+\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)', 'mock_noop()', s)
s = s.replace('return @callsuper();', 'return 0;').replace('@callsuper();', '')
s = re.sub(r'@(Str\w+)', r'S_\1', s)
s = re.sub(r'@(N\w+)', r'0', s)          # Objektverweise (@NSaveName ...)
left = [l for l in re.sub(r'/\*.*?\*/', '', s, flags=re.S).split('\n') if '@' in l]
assert not left, left[:5]

head = ['#include "mock.h"',
        'static struct { struct { sword R_left, R_top, R_right, R_bottom; } VI_bounds; Boolean NAPI_line; optr NCSI_name; } mockSelf, *pself = &mockSelf;']
for n, v in chunks:
    head.append('static const char S_%s[] = %s;' % (n, v))
head += protos
open(os.path.join(here, 'harness_gen.c'), 'w', encoding='latin-1').write('\n'.join(head) + '\n' + s)
print('harness_gen.c geschrieben')
, '', s, flags=re.M)

chunks = re.findall(r'@chunk char (\w+)\[\]\s*=\s*((?:"(?:[^"\\]|\\.)*"\s*)+);', s)
s = re.sub(r'^@include <[^>]*>\n', '', s, flags=re.M)
s = re.sub(r'^#include <[^>]*>\n', '', s, flags=re.M)
s = s.replace('@include "kdata.goh"', '#include "../Notensatz/kdata.goh"')
s = s.replace('@include "nglyph.goh"', '#include "../Notensatz/nglyph.goh"')
s = re.sub(r'^@class .*?^@endc;\n', '', s, flags=re.M | re.S)
s = re.sub(r'^@classdecl .*\n', '', s, flags=re.M)
s = re.sub(r'^@start (\w+).*?^@end \1;\n', '', s, flags=re.M | re.S)
# Drucken wird ueber DrawPage(…, FALSE) direkt geprueft
s = re.sub(r'^@method NContentClass, MSG_PRINT_\w+\n\{.*?^\}\n', '', s, flags=re.M | re.S)

MOUSE = 'void %s(sword xPosition, sword yPosition, word inputState, MouseReturnParams *retVal)'
KBD = 'void %s(word character, word flags, word state)'
sig = {
    'MSG_VIS_DRAW': 'void %s(GStateHandle gstate)',
    'MSG_VIS_RECALC_SIZE': 'dword %s(void)',
    'MSG_NP_NOTE': 'void %s(word note, word vel)',
    'MSG_NP_SET_INSTR': 'void %s(word instr)',
    'MSG_NP_OPEN_SELECTED': 'void %s(word entryNum, word entryFlags)',
    'MSG_NP_NOTIFY': 'void %s(optr text)',
    'MSG_NC_SET_DOT': 'void %s(word selectedBooleans)',
    'MSG_NC_SET_OPTIONS': 'void %s(word selectedBooleans)',
    'MSG_NC_IS_MODIFIED': 'Boolean %s(void)',
    'MSG_NC_WRITE_FILE': 'Boolean %s(FileHandle fh)',
    'MSG_NC_READ_FILE': 'word %s(FileHandle fh)',
    'MSG_NC_WRITE_MIDI': 'Boolean %s(FileHandle fh)',
    'MSG_NC_KEY': 'void %s(word character, word flags)',
    'MSG_META_KBD_CHAR': KBD,
    'MSG_META_START_SELECT': MOUSE,
    'MSG_META_PTR': MOUSE,
    'MSG_NC_G_LINEW': 'void %s(word selection)',
    'MSG_NC_G_DASH': 'void %s(word selection)',
    'MSG_NC_G_LINECOL': 'void %s(word selection)',
    'MSG_NC_G_FILLCOL': 'void %s(word selection)',
    'MSG_NC_G_PAT': 'void %s(word selection)',
    'MSG_NC_G_ARROWS': 'void %s(word selection)',
    'MSG_META_END_SELECT': MOUSE,
    'MSG_GEN_PROCESS_CLOSE_APPLICATION': 'word %s(void)',
    'MSG_NC_SET_TITLE_BAR': 'void %s(void)',
    'MSG_NC_SET_ZOOM': 'void %s(word selection, word num, word flags)',
    'MSG_NC_SET_STYLE': 'void %s(word selectedBooleans)',
    'MSG_VIS_TEXT_SET_FONT_ID': 'void %s(FontID fid, dword rangeEnd, dword rangeStart)',
    'MSG_VIS_TEXT_SET_POINT_SIZE': 'void %s(WWFixed pointSize, dword rangeEnd, dword rangeStart)',
    'MSG_VIS_TEXT_SET_TEXT_STYLE': 'void %s(word extBitsToClear, word extBitsToSet, TextStyle styleBitsToClear, TextStyle styleBitsToSet, dword rangeEnd, dword rangeStart)',
    'MSG_META_DOC_OUTPUT_INITIALIZE_DOCUMENT_FILE': 'Boolean %s(optr document, FileHandle file)',
    'MSG_NC_DOC_PACK': 'MemHandle %s(void)',
    'MSG_NC_DOC_UNPACK': 'Boolean %s(MemHandle h)',
    'MSG_NC_IMPORT_FILE': 'word %s(FileHandle fh)',
    'MSG_GEN_PROCESS_INSTALL_TOKEN': 'void %s(void)',
    'MSG_META_COLORED_OBJECT_SET_COLOR': 'void %s(ColorQuad colorQuad)',
    'MSG_META_COLORED_OBJECT_SET_DRAW_MASK': 'void %s(word drawMask)',
    'MSG_GEN_CONTROL_GET_INFO': 'void %s(GenControlBuildInfo *info)',
    'MSG_PROCESS_CREATE_UI_THREAD': 'Boolean %s(void *newThread, void *cls, word stackSize)',
}


def meth(m):
    cls, msg = m.group(1), m.group(2)
    name = cls + '_' + msg
    if msg in sig:
        return sig[msg] % name
    if msg.startswith('MSG_META_DOC_OUTPUT_'):
        return 'void %s(optr document, FileHandle file)' % name
    if msg.startswith('MSG_NC_SET') or msg.startswith('MSG_NP_SET'):
        return 'void %s(word selection)' % name
    return 'void %s(void)' % name


protos = []
for m in re.finditer(r'^@method (\w+), (\w+)', s, flags=re.M):
    protos.append(meth(m) + ';')
s = re.sub(r'^@method (\w+), (\w+)', meth, s, flags=re.M)

rep = {
    '@call o::MSG_VIS_TEXT_REPLACE_ALL_PTR(t, len)': 'mock_clip_set(t, len)',
    '(word) @call o::MSG_VIS_TEXT_GET_TEXT_SIZE()': 'mock_clip_len()',
    '@call o::MSG_VIS_TEXT_GET_ALL_BLOCK(0)': 'mock_clip_block()',
    'ev = @record null::MSG_META_NOTIFY_WITH_DATA_BLOCK(MANUFACTURER_ID_GEOWORKS, type, h);': 'mock_notify(type, h); ev = 0;',
    '@call NScore::MSG_VIS_VUP_CREATE_GSTATE()': 'mock_create_gstate()',
    '@call NOpenSel::MSG_GEN_FILE_SELECTOR_GET_SELECTION(fsName)': 'mock_getsel(fsName)',
    '@call text::MSG_VIS_TEXT_GET_ALL_PTR(fsName)': 'mock_gettext(fsName)',
    '@NContent, 1, MSG_NC_TICK': '0, 1, MSG_NC_TICK',
    '@NContent, 24,': '0, 24,',
}
for a, b in rep.items():
    s = s.replace(a, b)
s = re.sub(r'^@prototype.*$', '', s, flags=re.M)
s = re.sub(r'@(call|send) \{\w+\} ', r'@\1 ', s)   # Aufruf-Muster {PROTO}
s = re.sub(r'@(?:send|call) process::(MSG_NP_\w+)\(', r'NProcessClass_\1(', s)
s = re.sub(r'@(?:send|call) NContent::(MSG_NC_\w+)\(', r'NContentClass_\1(', s)
s = re.sub(r'@send curDoc::MSG_GEN_DOCUMENT_MARK_DIRTY\(\)', 'mockDirty++', s)
s = re.sub(r'@send self::(MSG_NP_\w+)\(', r'NProcessClass_\1(', s)
s = re.sub(r'@send self::(MSG_NC_\w+)\(', r'NContentClass_\1(', s)
s = re.sub(r'@send gfxObj\[i\]::MSG_\w+\([^)]*\)', 'mock_noop()', s)
s = re.sub(r'@(?:call|send)\s+\w+::MSG_\w+\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)', 'mock_noop()', s)
s = s.replace('return @callsuper();', 'return 0;').replace('@callsuper();', '')
s = re.sub(r'@(Str\w+)', r'S_\1', s)
s = re.sub(r'@(N\w+)', r'0', s)          # Objektverweise (@NSaveName ...)
left = [l for l in re.sub(r'/\*.*?\*/', '', s, flags=re.S).split('\n') if '@' in l]
assert not left, left[:5]

head = ['#include "mock.h"',
        'static struct { struct { sword R_left, R_top, R_right, R_bottom; } VI_bounds; Boolean NAPI_line; optr NCSI_name; } mockSelf, *pself = &mockSelf;']
for n, v in chunks:
    head.append('static const char S_%s[] = %s;' % (n, v))
head += protos
open(os.path.join(here, 'harness_gen.c'), 'w', encoding='latin-1').write('\n'.join(head) + '\n' + s)
print('harness_gen.c geschrieben')
