#!/usr/bin/env python3
"""Macht aus Notensatz/notensat.goc und den Modulen (nsound, nlayout,\nndraw, nfile, nmidi, nclip)
reines C fuer den Pruefstand (gcc). Die GEOS-Teile (Objekte, Klassen,
Nachrichten) werden ersetzt: Methoden werden zu C-Funktionen
"Klasse_NACHRICHT", Aufrufe an Oberflaechenobjekte zu mock_noop()."""
import re, os
here = os.path.dirname(os.path.abspath(__file__))
src = os.path.join(here, '..', 'Notensatz')


# Seit 2.3.1 liegen die Quellen in Unterordnern (Main, Score, File ...).
# Der Pruefstand sucht sie nach Namen und nimmt die Ordner aus den
# @include-Zeilen heraus.
where = {f: os.path.join(d, f) for d, _, fs in os.walk(src) for f in fs}


def load(name):
    text = open(where[name], encoding='latin-1').read()
    return re.sub(r'^(@include ")\w+/', r'\1', text, flags=re.M)


s = load('notensat.goc')
for part in ('nlang.goh', 'nmenu.goh', 'ndialog.goh', 'nbar.goh'):
    s = re.sub(r'@include "%s".*' % part, lambda m: load(part), s)
s = s.replace('@include "nlang.goh"\n', '')
# Musterumbau 2.0.1: Implementierungen stehen in eigenen .goc-Modulen.
# Der Pruefstand haengt sie ans Hauptmodul (eine Uebersetzungseinheit
# wie frueher die eingebundenen .goh-Dateien) und loescht ihre
# Include-/Extern-Zeilen; die Schnittstellen (.goh) kommen einmal
# ueber das Hauptmodul herein.
seen_data = set()
for mod in ('nsound', 'nlayout', 'ndraw', 'nfile', 'nmidi', 'nclip',
            'nscore', 'ntext', 'nops', 'nmarks', 'nverse', 'nloop', 'nexpr'):
    body = load(mod + '.goc')
    body = re.sub(r'^@ifdef NS_LANG_EN\n.*?^@endif\n', '', body,
                  flags=re.M | re.S)
    for data in ('kdata.goh', 'nglyph.goh'):
        if data in seen_data:
            body = body.replace('@include "%s"' % data, '')
        elif '@include "%s"' % data in body:
            seen_data.add(data)
            body = body.replace('@include "%s"' % data,
                                '#include "%s"' % os.path.relpath(where[data], here))
    body = re.sub(r'^@(include|extern|classdecl) .*\n', '', body, flags=re.M)
    body = re.sub(r'^#include <[^>]*>\n', '', body, flags=re.M)
    body = re.sub(r'^#define KDATA_\w+ 1\n', '', body, flags=re.M)
    s += '\n' + body
for part in ('ntypes.goh', 'nclasses.goh', 'ngrobj.goh', 'nstate.goh',
             'nsound.goh', 'nlayout.goh', 'ndraw.goh', 'nfile.goh',
             'nmidi.goh', 'nclip.goh', 'nops.goh', 'nmarks.goh', 'nverse.goh', 'nloop.goh', 'nexpr.goh'):
    s = s.replace('@include "%s"' % part, load(part))

# Die Oberflaechentexte stehen seit der englischen Fassung als
# @define-Makros in zwei @ifdef-Zweigen. Der Host-Pruefstand kann
# damit nichts anfangen, deshalb wird hier die deutsche Fassung
# herausgeschnitten und @define zu #define gemacht. Geprueft wird
# so der deutsche Programmablauf; die englischen Texte unterscheiden
# sich nur in den Zeichenketten.
# Sprach-Makros: deutsche Fassung pruefen (@ifdef NS_LANG_EN .. @else
# .. @endif -> else-Zweig behalten, @define -> #define)
s = re.sub(r'^@ifdef NS_LANG_EN\n.*?^@else\n', '', s, flags=re.M | re.S)
s = re.sub(r'^@endif\n', '', s, flags=re.M)
s = re.sub(r'^@(ifndef|define) .*\n', '', s, flags=re.M)
# ngrobj.goh: Klassen nur im Grafikmodul, Host braucht sie nicht
s = re.sub(r'^@ifdef NGROBJ_IMPL\n.*?^@else\n', '', s, flags=re.M | re.S)
s = re.sub(r'^@define ', '#define ', s, flags=re.M)

chunks = re.findall(r'@chunk char (\w+)\[\]\s*=\s*((?:"(?:[^"\\]|\\.)*"\s*)+);', s)
s = re.sub(r'^@include <[^>]*>\n', '', s, flags=re.M)
s = re.sub(r'^#include <[^>]*>\n', '', s, flags=re.M)
s = s.replace('@include "kdata.goh"', '#include "../Notensatz/Sound/kdata.goh"')
s = s.replace('@include "nglyph.goh"', '#include "../Notensatz/Art/nglyph.goh"')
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
    'MSG_NC_SET_TRI': 'void %s(word selectedBooleans)',
    'MSG_NC_SET_OPTIONS': 'void %s(word selectedBooleans)',
    'MSG_NC_SET_SHOW_BARS': 'void %s(word selectedBooleans)',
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
    'MSG_GEN_DOCUMENT_INITIALIZE_DOCUMENT_FILE': 'Boolean %s(optr document, FileHandle file)',
    'MSG_GEN_DOCUMENT_ATTACH_UI_TO_DOCUMENT': 'void %s(optr document, FileHandle file)',
    'MSG_GEN_DOCUMENT_DETACH_UI_FROM_DOCUMENT': 'void %s(optr document, FileHandle file)',
    'MSG_GEN_DOCUMENT_WRITE_CACHED_DATA_TO_FILE': 'void %s(optr document, FileHandle file)',
    'MSG_GEN_DOCUMENT_READ_CACHED_DATA_FROM_FILE': 'void %s(optr document, FileHandle file)',
    'MSG_NC_DOC_PACK': 'MemHandle %s(FileHandle file)',
    'MSG_NC_DOC_ATTACH': 'Boolean %s(FileHandle file, word bodyBlock)',
    'MSG_NP_DOC_SAVE': 'void %s(FileHandle file)',
    'MSG_NC_G_LAYER': 'void %s(word selection)',
    'MSG_META_LARGE_START_SELECT': 'void %s(MouseReturnParams *retVal, void *largeMouseDataStruct)',
    'MSG_META_LARGE_DRAG_SELECT': 'void %s(MouseReturnParams *retVal, void *largeMouseDataStruct)',
    'MSG_META_LARGE_END_SELECT': 'void %s(MouseReturnParams *retVal, void *largeMouseDataStruct)',
    'MSG_PRINT_START_PRINTING': 'void %s(GStateHandle gstate)',
    'MSG_NC_DOC_UNPACK': 'Boolean %s(MemHandle h)',
    'MSG_NC_IMPORT_FILE': 'word %s(FileHandle fh)',
    'MSG_NC_IMPORT_MIDI': 'word %s(FileHandle fh)',
    'MSG_NP_MIDI_OPEN_SELECTED': 'void %s(word entryNum, word entryFlags)',
    'MSG_GEN_PROCESS_INSTALL_TOKEN': 'void %s(void)',
    'MSG_META_COLORED_OBJECT_SET_COLOR': 'void %s(ColorQuad colorQuad)',
    'MSG_META_COLORED_OBJECT_SET_DRAW_MASK': 'void %s(word drawMask)',
    'MSG_GEN_CONTROL_GET_INFO': 'void %s(GenControlBuildInfo *info)',
    'MSG_GEN_CONTROL_TWEAK_DUPLICATED_TOOLBOX_UI': 'void %s(MemHandle toolBlock, word toolboxFeatures)',
    'MSG_NNC_FIND_TOOL': 'optr %s(word tmpl, word feat)',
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
    'notifyEvent = @record null::MSG_META_NOTIFY_WITH_DATA_BLOCK(MANUFACTURER_ID_GEOWORKS, type, h);': 'mock_notify(type, h); notifyEvent = 0;',
    # liefert eine Objektadresse; neuere gcc (ab 14) lehnen Zahl -> Zeiger ab
    '@call ctrl::MSG_NNC_FIND_TOOL(OptrToChunk(tmpl), feat)': 'NNoteControlClass_MSG_NNC_FIND_TOOL(OptrToChunk(tmpl), feat)',
    '@call NDocGroup::MSG_GEN_DOCUMENT_GROUP_GET_VIEW()': '(optr) 0',
    '@call NScore::MSG_VIS_VUP_CREATE_GSTATE()': 'mock_create_gstate()',
    '@call NOpenSel::MSG_GEN_FILE_SELECTOR_GET_SELECTION(fsName)': 'mock_getsel(fsName)',
    '@call text::MSG_VIS_TEXT_GET_ALL_PTR(fsName)': 'mock_gettext(fsName)',
    '@NContent, 1, MSG_NC_TICK': '0, 1, MSG_NC_TICK',
    '@NContent, 24,': '0, 24,',
    # MSG_GEN_DOCUMENT_GROUP_GET_VIEW liefert einen optr, keinen dword.
    'curView = @call NDocGroup::MSG_GEN_DOCUMENT_GROUP_GET_VIEW();': 'curView = mock_get_view();',
}
for a, b in rep.items():
    s = s.replace(a, b)
# Der Dokumentgruppen-Aufruf liefert einen optr. Vor der allgemeinen
# Ersetzung von Objektaufrufen abfangen, damit kein dword-Mock entsteht.
s = re.sub(r'curView\s*=\s*@call\s+NDocGroup::MSG_GEN_DOCUMENT_GROUP_GET_VIEW\(\)\s*;',
            'curView = mock_get_view();', s)
s = re.sub(r'^@prototype.*$', '', s, flags=re.M)
s = re.sub(r'@(call|send) \{\w+\} ', r'@\1 ', s)   # Aufruf-Muster {PROTO}
s = s.replace('@send, forceQueue ', '@send ')      # Warteschlange: hier sofort
s = re.sub(r'@(?:send|call) process::(MSG_NC_(?:UNDO|REDO))\(', r'NProcessClass_\1(', s)
s = re.sub(r'@(?:send|call) process::(MSG_NP_\w+)\(', r'NProcessClass_\1(', s)
s = re.sub(r'@(?:send|call) NContent::(MSG_NC_\w+)\(', r'NContentClass_\1(', s)
s = re.sub(r'@send g_curDoc::MSG_GEN_DOCUMENT_MARK_DIRTY\(\)', 'mockDirty++', s)
s = re.sub(r'@(?:call|send) g_curDoc::(MSG_NC_(?:DOC_\w+|NEW|TICK|REDRAW))\(', r'NContentClass_\1(', s)
s = re.sub(r'@(?:call|send) g_curDoc::(MSG_NP_\w+)\(', r'NProcessClass_\1(', s)
s = re.sub(r'@(?:send|call) self::(MSG_META_DOC_OUTPUT_\w+)\(', r'NContentClass_\1(', s)
s = re.sub(r'@send self::(MSG_NP_\w+)\(', r'NProcessClass_\1(', s)
s = re.sub(r'@send self::(MSG_NC_\w+)\(', r'NContentClass_\1(', s)
s = re.sub(r'@send gfxObj\[i\]::MSG_\w+\([^)]*\)', 'mock_noop()', s)
# Ansichtssprung-Zaehler (Fehlerfix 22.12.2026): Rollen zum
# Cursor und Dokumentgrenzen-Meldungen zaehlen statt mock_noop
s = re.sub(r'@send g_curView::MSG_GEN_VIEW_MAKE_RECT_VISIBLE\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)',
           '(mockMakeVisible++)', s, flags=re.S)
s = re.sub(r'@send g_curView::MSG_GEN_VIEW_SET_DOC_BOUNDS\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)',
           '(mockSetDocBounds++)', s, flags=re.S)
s = re.sub(r'@(?:call|send)\s+\w+(?:\(\))?::MSG_\w+\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)', 'mock_noop()', s, flags=re.S)
s = s.replace('return @callsuper();', 'return 0;').replace('@callsuper()', '0').replace('@callsuper;', '')
s = re.sub(r'@(Str\w+)', r'S_\1', s)
s = re.sub(r'@(N\w+)', r'0', s)          # Objektverweise (@NSaveName ...)
left = [l for l in re.sub(r'/\*.*?\*/', '', s, flags=re.S).split('\n') if '@' in l]
assert not left, left[:5]

head = ['#include "mock.h"', 'static optr oself;', 'static word message;', 'static Boolean isSave;', '#define ObjDerefGen(o) (&mockSelf)',
        'typedef struct { struct { sword R_left, R_top, R_right, R_bottom; } VI_bounds; Boolean NAPI_line; optr NCSI_name; optr GDI_display; FileHandle GDI_fileHandle; word GDI_attrs; ChunkHandle NNCI_name; word NNCI_group; } NContentInstance;',
        'static NContentInstance mockSelf, *pself = &mockSelf;']
for n, v in chunks:
    head.append('static const char S_%s[] = %s;' % (n, v))
head += protos
stubs = '''
/* ---- 2.0 grobj-Stubs (Host) ---- */
optr GfxHeadOptr(void) { return 0; }
optr GfxSheetOptr(void) { return 0; }
Boolean GfxDocAttach(FileHandle f) { (void)f; return TRUE; }
void GfxDocDetach(void) {}
word GfxDocBodyBlock(void) { return 0; }
void GfxSetBodyBlock(word b) { (void)b; }
Boolean GfxConvertOld(GObj *objs, word n, byte *data, word dLen)
{ word i; (void)data; (void)dLen;
  for (i = 0; i < n; i++) { mockGfxConverted++;
    if (objs[i].type < 16) mockGfxTypes[objs[i].type]++;
    mockGfxChild[(objs[i].flags & GF_BACK) ? 0 : 1]++; }
  return TRUE; }
void GfxClearAll(void) { mockGfxChild[0] = mockGfxChild[1] = 0; }
word GfxSelCount(void) { return mockGfxSel; }
void GfxSelNone(void) { mockGfxSel = 0; }
Boolean GfxEditing(void) { return FALSE; }
void GfxEndEdit(void) {}
void GfxTextKey(word c, word f, word st) { (void)c; (void)f; (void)st; }
Boolean GfxIsPointerTool(void) { return TRUE; }
void GfxSetPointerTool(void) {}
void GfxSetTool(word m) { (void)m; }
void GfxActivateForMode(void) {}
void GfxLayoutChanged(word a, word b) { (void)a; (void)b; }
void GfxDrawBackHandles(GStateHandle g) { (void)g; }
Boolean GfxDrawLayer(GStateHandle g, word p, Boolean b, Boolean pr,
                     sword x0, sword y0, sword x1, sword y1)
{ word layer = b ? 0 : 1; RectDWord *o = &mockGfxObj[layer];
  (void)g; (void)p; (void)pr;
  mockGfxDrawCalls++;
  mockGfxClip[0] = x0; mockGfxClip[1] = y0;
  mockGfxClip[2] = x1; mockGfxClip[3] = y1;
  /* Wie ngrobj.goc: leere Ebene oder Objekt ausserhalb des
   * Ausschnitts (4 Punkte Zugabe) wird nicht gezeichnet. */
  if (!mockGfxChild[layer]) return FALSE;
  if (o->RD_right + 4 < x0 || o->RD_left - 4 > x1 ||
      o->RD_bottom + 4 < y0 || o->RD_top - 4 > y1) return FALSE;
  mockGfxDrawn++;
  return TRUE; }
void GfxArrange(word c) { (void)c; }
void GfxDeleteSel(void) { StopPlay(); mockGfxDeleted++; mockGfxSel = 0; }
void GfxPolyEnd(void) {}
Boolean GfxPolyActive(void) { return FALSE; }
Boolean GfxPolyDone(void) { return FALSE; }
Boolean GfxPolyKey(word c, word f) { (void)c; (void)f; return FALSE; }
void GfxLineWidth(word q) { (void)q; }
void GfxLineStyle(word d) { (void)d; }
void GfxLineArrows(word e) { (void)e; }
Boolean GfxGestureKey(word c, word f, word s) { (void)c; (void)f; (void)s; return FALSE; }
void GfxToLayer(word l) { (void)l; }
void GfxDocLoaded(void) {}
void GfxSetLayer(word l) { (void)l; }
word GfxLayer(void) { return 1; }
/* Wie ngrobj.goc: nur Entf/Rueckschritt, Pfeile, Esc gehoeren
 * der Markierung, alles andere (F5, Notennamen) bleibt frei. */
word GfxKeyAction(word c, word f)
{ if (f & CF_RELEASE) return GK_NONE;
  if ((c >> 8) != CS_CONTROL) return GK_NONE;
  switch ((byte)c) {
  case VC_DEL: case VC_BACKSPACE: return GK_DELETE;
  case VC_LEFT: return GK_LEFT;
  case VC_RIGHT: return GK_RIGHT;
  case VC_UP: return GK_UP;
  case VC_DOWN: return GK_DOWN;
  case VC_ESCAPE: return GK_ESCAPE;
  default: return GK_NONE; } }
Boolean GfxKey(word c, word f)
{ word a = GfxKeyAction(c, f);
  if (a == GK_NONE || !mockGfxSel) return FALSE;
  if (a == GK_DELETE) GfxDeleteSel();
  else if (a == GK_ESCAPE) { StopPlay(); GfxSelNone(); }
  return TRUE; }
Boolean GfxClipboardCopy(Boolean c) { (void)c; return FALSE; }
Boolean GfxClipboardPaste(void) { return FALSE; }
Boolean GfxClipboardHasGrobj(void) { return FALSE; }
word GfxTransferTake(word l, sword *x, sword *y)
{ (void)l; *x = *y = 0; mockTransferTake++; return 0; }
Boolean GfxTransferRestore(word l, word c, sword x, sword y)
{ (void)l; (void)c; (void)x; (void)y; return TRUE; }
void GfxTransferFree(word c) { (void)c; }
word mockGfxKB;                 /* vorgetaeuschte Groesse der Grafikketten */
word GfxTransferKB(word c) { (void)c; return mockGfxKB; }
word GfxTransferTakeTo(word l, FileHandle f, sword *x, sword *y)
{ (void)l; (void)f; *x = *y = 0; return 0; }
Boolean GfxTransferRestoreFrom(word l, FileHandle f, word c, sword x, sword y)
{ (void)l; (void)f; (void)c; (void)x; (void)y; return TRUE; }
void GfxTransferFreeIn(FileHandle f, word c) { (void)f; (void)c; }
Boolean GfxIsOpen(void) { return TRUE; }
void GfxPositionBodies(void) {}
void GfxInvalidateAll(void) { mockInvalidateAll++; }
void GfxInvalidateBodies(void) {}
void GfxAddTextFrame(const char *t, word n) { (void)t; (void)n; }
VerseBox mockVerse[32]; word mockVerses, mockVersePage; sdword mockLowest;
void GfxAddVerse(word page, sword x, sword y, sword w, sword h, const char *t, word len, const TextFmt *tf)
{ VerseBox *b = &mockVerse[mockVerses++]; (void)t; (void)tf; mockVersePage = page;
  b->VB_x = x; b->VB_y = y; b->VB_w = w; b->VB_h = h; b->VB_len = len; }
sdword GfxLowest(sdword a, sdword b, sdword c, sdword d) { (void)a; (void)b; (void)c; (void)d; return mockLowest; }
void GfxSuspendNotify(Boolean o) { (void)o; }
optr GfxActiveBody(void) { return 0; }
word GfxFingerprint(word l) { return (word)(mockGfxChild[l] * 131 + l); }
'''
open(os.path.join(here, 'harness_gen.c'), 'w', encoding='latin-1').write('\n'.join(head) + '\n' + s + stubs)
print('harness_gen.c geschrieben')
, '', s, flags=re.M)
s = re.sub(r'@(call|send) \{\w+\} ', r'@\1 ', s)   # Aufruf-Muster {PROTO}
s = re.sub(r'@(?:send|call) process::(MSG_NP_\w+)\(', r'NProcessClass_\1(', s)
s = re.sub(r'@(?:send|call) NContent::(MSG_NC_\w+)\(', r'NContentClass_\1(', s)
s = re.sub(r'@send curDoc::MSG_GEN_DOCUMENT_MARK_DIRTY\(\)', 'mockDirty++', s)
s = re.sub(r'@(?:call|send) curDoc::(MSG_NC_(?:DOC_\w+|NEW|TICK|REDRAW))\(', r'NContentClass_\1(', s)
s = re.sub(r'@(?:call|send) curDoc::(MSG_NP_\w+)\(', r'NProcessClass_\1(', s)
s = re.sub(r'@(?:send|call) self::(MSG_META_DOC_OUTPUT_\w+)\(', r'NContentClass_\1(', s)
s = re.sub(r'@send self::(MSG_NP_\w+)\(', r'NProcessClass_\1(', s)
s = re.sub(r'@send self::(MSG_NC_\w+)\(', r'NContentClass_\1(', s)
s = re.sub(r'@send gfxObj\[i\]::MSG_\w+\([^)]*\)', 'mock_noop()', s)
# Ansichtssprung-Zaehler (Fehlerfix 22.12.2026): Rollen zum
# Cursor und Dokumentgrenzen-Meldungen zaehlen statt mock_noop
s = re.sub(r'@send curView::MSG_GEN_VIEW_MAKE_RECT_VISIBLE\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)',
           '(mockMakeVisible++)', s, flags=re.S)
s = re.sub(r'@send curView::MSG_GEN_VIEW_SET_DOC_BOUNDS\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)',
           '(mockSetDocBounds++)', s, flags=re.S)
s = re.sub(r'@(?:call|send)\s+\w+(?:\(\))?::MSG_\w+\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)', 'mock_noop()', s, flags=re.S)
s = s.replace('return @callsuper();', 'return 0;').replace('@callsuper()', '0').replace('@callsuper;', '')
s = re.sub(r'@(Str\w+)', r'S_\1', s)
s = re.sub(r'@(N\w+)', r'0', s)          # Objektverweise (@NSaveName ...)
left = [l for l in re.sub(r'/\*.*?\*/', '', s, flags=re.S).split('\n') if '@' in l]
assert not left, left[:5]

head = ['#include "mock.h"', 'static optr oself;', '#define ObjDerefGen(o) (&mockSelf)',
        'static struct { struct { sword R_left, R_top, R_right, R_bottom; } VI_bounds; Boolean NAPI_line; optr NCSI_name; optr GDI_display; FileHandle GDI_fileHandle; ChunkHandle NNCI_name; word NNCI_group; } mockSelf, *pself = &mockSelf;']
for n, v in chunks:
    head.append('static const char S_%s[] = %s;' % (n, v))
head += protos
stubs = '''
/* ---- 2.0 grobj-Stubs (Host) ---- */
optr GfxHeadOptr(void) { return 0; }
optr GfxSheetOptr(void) { return 0; }
Boolean GfxDocAttach(FileHandle f) { (void)f; return TRUE; }
void GfxDocDetach(void) {}
word GfxDocBodyBlock(void) { return 0; }
void GfxSetBodyBlock(word b) { (void)b; }
Boolean GfxConvertOld(GObj *objs, word n, byte *data, word dLen)
{ word i; (void)data; (void)dLen;
  for (i = 0; i < n; i++) { mockGfxConverted++;
    if (objs[i].type < 16) mockGfxTypes[objs[i].type]++;
    mockGfxChild[(objs[i].flags & GF_BACK) ? 0 : 1]++; }
  return TRUE; }
void GfxClearAll(void) { mockGfxChild[0] = mockGfxChild[1] = 0; }
word GfxSelCount(void) { return mockGfxSel; }
void GfxSelNone(void) { mockGfxSel = 0; }
Boolean GfxIsPointerTool(void) { return TRUE; }
void GfxSetPointerTool(void) {}
void GfxSetTool(word m) { (void)m; }
void GfxActivateForMode(void) {}
void GfxLayoutChanged(word a, word b) { (void)a; (void)b; }
Boolean GfxDrawLayer(GStateHandle g, word p, Boolean b, Boolean pr,
                     sword x0, sword y0, sword x1, sword y1)
{ word layer = b ? 0 : 1; RectDWord *o = &mockGfxObj[layer];
  (void)g; (void)p; (void)pr;
  mockGfxDrawCalls++;
  mockGfxClip[0] = x0; mockGfxClip[1] = y0;
  mockGfxClip[2] = x1; mockGfxClip[3] = y1;
  /* Wie ngrobj.goc: leere Ebene oder Objekt ausserhalb des
   * Ausschnitts (4 Punkte Zugabe) wird nicht gezeichnet. */
  if (!mockGfxChild[layer]) return FALSE;
  if (o->RD_right + 4 < x0 || o->RD_left - 4 > x1 ||
      o->RD_bottom + 4 < y0 || o->RD_top - 4 > y1) return FALSE;
  mockGfxDrawn++;
  return TRUE; }
void GfxArrange(word c) { (void)c; }
void GfxDeleteSel(void) { StopPlay(); mockGfxDeleted++; mockGfxSel = 0; }
void GfxDrawHandles(GStateHandle g, word z) { (void)g; (void)z; mockGfxHandles++; }
void GfxToLayer(word l) { (void)l; }
void GfxDocLoaded(void) {}
void GfxSetLayer(word l) { (void)l; }
word GfxLayer(void) { return 1; }
/* Wie ngrobj.goc: nur Entf/Rueckschritt, Pfeile, Esc gehoeren
 * der Markierung, alles andere (F5, Notennamen) bleibt frei. */
word GfxKeyAction(word c, word f)
{ if (f & CF_RELEASE) return GK_NONE;
  if ((c >> 8) != CS_CONTROL) return GK_NONE;
  switch ((byte)c) {
  case VC_DEL: case VC_BACKSPACE: return GK_DELETE;
  case VC_LEFT: return GK_LEFT;
  case VC_RIGHT: return GK_RIGHT;
  case VC_UP: return GK_UP;
  case VC_DOWN: return GK_DOWN;
  case VC_ESCAPE: return GK_ESCAPE;
  default: return GK_NONE; } }
Boolean GfxKey(word c, word f)
{ word a = GfxKeyAction(c, f);
  if (a == GK_NONE || !mockGfxSel) return FALSE;
  if (a == GK_DELETE) GfxDeleteSel();
  else if (a == GK_ESCAPE) { StopPlay(); GfxSelNone(); }
  return TRUE; }
Boolean GfxClipboardCopy(Boolean c) { (void)c; return FALSE; }
Boolean GfxClipboardPaste(void) { return FALSE; }
Boolean GfxClipboardHasGrobj(void) { return FALSE; }
word GfxTransferTake(word l, sword *x, sword *y)
{ (void)l; *x = *y = 0; mockTransferTake++; return 0; }
Boolean GfxTransferRestore(word l, word c, sword x, sword y)
{ (void)l; (void)c; (void)x; (void)y; return TRUE; }
void GfxTransferFree(word c) { (void)c; }
word GfxTransferTakeTo(word l, FileHandle f, sword *x, sword *y)
{ (void)l; (void)f; *x = *y = 0; return 0; }
Boolean GfxTransferRestoreFrom(word l, FileHandle f, word c, sword x, sword y)
{ (void)l; (void)f; (void)c; (void)x; (void)y; return TRUE; }
void GfxTransferFreeIn(FileHandle f, word c) { (void)f; (void)c; }
Boolean GfxIsOpen(void) { return TRUE; }
void GfxPositionBodies(void) {}
void GfxInvalidateAll(void) { mockInvalidateAll++; }
void GfxInvalidateBodies(void) {}
void GfxAddTextFrame(const char *t, word n) { (void)t; (void)n; }
void GfxSuspendNotify(Boolean o) { (void)o; }
optr GfxActiveBody(void) { return 0; }
word GfxFingerprint(word l) { return (word)(mockGfxChild[l] * 131 + l); }
'''
open(os.path.join(here, 'harness_gen.c'), 'w', encoding='latin-1').write('\n'.join(head) + '\n' + s + stubs)
print('harness_gen.c geschrieben')
