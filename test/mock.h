#include <unistd.h>
/* Pruefstand des Notensatzes: GEOS-Typen und -Funktionen fuer gcc
 * nachgebildet (aus dem Klavier uebernommen und erweitert).
 * Zeichenbefehle werden als Text protokolliert (render.py malt sie),
 * Dateien landen wirklich auf der Platte (Ordner out/). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef uint8_t byte; typedef int8_t sbyte;
typedef uint16_t word; typedef int16_t sword;
typedef uint32_t dword; typedef int32_t sdword;
typedef int Boolean;
#define TRUE 1
#define FALSE 0
typedef const char *optr;
typedef word MemHandle; typedef word GStateHandle; typedef word TimerHandle;
typedef word FileHandle; typedef word DiskHandle;
typedef word GenFileSelectorEntryFlags;
typedef dword WWFixedAsDWord;
typedef word FontID;
typedef byte TextStyle;
#define NullHandle 0
#define MakeWWFixed(x) ((WWFixedAsDWord) ((x) * 65536L))
typedef struct { sword P_x, P_y; } Point;
typedef struct { word flags; } MouseReturnParams;
#define MRF_PROCESSED 0x8000
#define MAKE_SIZE_DWORD(w, h) (((dword) (h) << 16) | (word) (w))
#define VOF_GEOMETRY_INVALID 0x80
#define VOF_IMAGE_INVALID 0x20
#define VUM_DELAYED_VIA_UI_QUEUE 3
#define CF_INDEX 0
#define CF_RGB 2
#define ODD_EVEN 0
#define TS_BOLD 0x20
#define TS_ITALIC 0x10
#define TS_UNDERLINE 0x01
#define FID_DTC_URW_MONO 0x1a00
#define FID_DTC_URW_SANS 0x1200
#define FID_DTC_URW_ROMAN 0x1000
#define CS_CONTROL 0xff
#define CS_BSW 0
#define C_SPACE ' '
#define VC_RIGHT 0x92
#define VC_LEFT 0x93
#define VC_UP 0x90
#define VC_DOWN 0x91
#define VC_F1 0x80
#define VC_F11 0x8a
#define VC_ESCAPE 0x9b
#define VC_F5 0x84
#define VC_F6 0x85
#define VC_HOME 0x94
#define VC_END 0x95
#define VC_LSHIFT 0xe4
#define VC_RSHIFT 0xe5
#define VC_NUMPAD_1 '1'
#define VC_NUMPAD_9 '9'

#define VC_PREVIOUS 0x96
#define VC_NEXT 0x97
#define VC_DEL 0x9a
#define VC_BACKSPACE 0x08
#define VC_TAB 0x09
#define VC_ENTER 0x0d
#define VC_INS 0x98
#define GIGS_NONE 0xffff
#define FID_NAME_LEN 20
#define FEF_ALPHABETIZE 0x80
#define FEF_OUTLINES 0x01
typedef struct { FontID FES_ID; char FES_name[FID_NAME_LEN]; } FontEnumStruct;
/* drei Schriften wie in FreeGEOS */
static inline word GrEnumFonts(FontEnumStruct *b, word n, byte fl, word fam)
{
    static const FontEnumStruct f[3] = {
        { FID_DTC_URW_MONO, "URW Mono" }, { FID_DTC_URW_ROMAN, "URW Roman" },
        { FID_DTC_URW_SANS, "URW Sans" } };
    word i;
    for (i = 0; i < 3 && i < n; i++) b[i] = f[i];
    return i;
}
#define SS_LSHIFT 0x08
#define SS_RSHIFT 0x04
#define HT_NORMAL_HELP 0
#define TIMER_EVENT_ONE_SHOT 4
#define TIMER_EVENT_CONTINUAL 6
#define MSG_NP_PUMP 1
#define MSG_NC_TICK 2
#define MSG_NC_PREVIEW_OFF 3
#define C_BLACK 0
#define ConstructOptr(h, c) 0
#define GeodeGetProcessHandle() 0
#define VUM_DELAYED_VIA_UI_QUEUE 3

/* Klang */
typedef word SoundDriverCapability;
typedef word SupportedEnvelopeFormat;
typedef struct { word SFD_manufact; word SFD_format; word SFD_rate; byte SFD_playFlags; } SampleFormatDescription;
#define DACPF_CATENATE 0x80
#define MANUFACTURER_ID_GEOWORKS 0
#define SOUND_ERROR_NO_ERRORS 0
#define SP_STANDARD 30
#define SSDTT_MSEC 8
#define IT_STANDARD_TABLE 0
typedef enum { IP_ACOUSTIC_GRAND_PIANO = 0, IP_ELECTRIC_PIANO_1 = 4, IP_HARPSICHORD = 6,
    IP_CELESTA = 8, IP_MUSIC_BOX = 10, IP_VIBRAPHONE = 11, IP_DRAWBAR_ORGAN = 16,
    IP_CHURCH_ORGAN = 19, IP_REED_ORGAN = 20, IP_ACCORDION = 21, IP_ORCHESTRAL_HARP = 46,
    IP_STRING_ENSEMBLE_1 = 48 } InstrumentPatch;
#define DYNAMIC_FF 0xd000

extern FILE *LOG;
extern dword mockTime;
extern int mockMax, fmNotes, dlgCount;
/* Zaehler der Flacker-Messung (siehe test/main.c, Abschnitte 16/17):
 * Die Mock-Grafikfunktionen unten addieren Flaechen und Befehle,
 * statt wirklich zu zeichnen. */
extern long mockFillArea; extern int mockDrawCnt;
extern long mockWhiteArea;   /* weiss gefuellte Flaeche (Loeschen) */
extern sword mockMaskL, mockMaskT, mockMaskR, mockMaskB;
extern char mockSelName[64], mockSaveName[64];

static word mockAreaCol;
static inline void GrSetAreaColor(GStateHandle g, int f, word r, word gg, word b) { mockAreaCol = r; fprintf(LOG, "AREA %d %d %d %d\n", f, r, gg, b); }
static inline void GrSetTextColor(GStateHandle g, int f, word r, word gg, word b) { fprintf(LOG, "TCOL %d %d %d %d\n", f, r, gg, b); }
static inline void GrSetLineColor(GStateHandle g, int f, word r, word gg, word b) { fprintf(LOG, "LCOL %d %d %d %d\n", f, r, gg, b); }
static word curFont = 12, curFontId;
static inline void GrSetFont(GStateHandle g, FontID id, WWFixedAsDWord sz) { curFont = sz >> 16; curFontId = id; fprintf(LOG, "FONT %d %d\n", curFont, id); }
static inline void GrSetTextStyle(GStateHandle g, TextStyle set, TextStyle reset) { fprintf(LOG, "STYLE %d %d\n", set, reset); }
static inline void GrFillRect(GStateHandle g, sword l, sword t, sword r, sword b) { long w = r - l, h = b - t; if (w < 0) w = -w; if (h < 0) h = -h; mockFillArea += w * h; if (mockAreaCol == 15) mockWhiteArea += w * h; mockDrawCnt++; fprintf(LOG, "FRECT %d %d %d %d\n", l, t, r, b); }
static inline void GrFillEllipse(GStateHandle g, sword l, sword t, sword r, sword b) { mockDrawCnt++; fprintf(LOG, "FELL %d %d %d %d\n", l, t, r, b); }
static inline void GrDrawEllipse(GStateHandle g, sword l, sword t, sword r, sword b) { fprintf(LOG, "DELL %d %d %d %d\n", l, t, r, b); }
static inline void GrDrawLine(GStateHandle g, sword a, sword b, sword c, sword d) { fprintf(LOG, "LINE %d %d %d %d\n", a, b, c, d); }
static inline void GrSetLineWidth(GStateHandle g, WWFixedAsDWord w) { fprintf(LOG, "LW %d\n", (int) (w >> 16)); }
static inline void GrFillPolygon(GStateHandle g, int rule, const Point *p, word n) { word i; mockDrawCnt++; fprintf(LOG, "FPOLY %d", n); for (i = 0; i < n; i++) fprintf(LOG, " %d %d", p[i].P_x, p[i].P_y); fprintf(LOG, "\n"); }
static inline void GrDrawText(GStateHandle g, sword x, sword y, const char *s, word n) { if (!n) n = strlen(s); mockDrawCnt++; fprintf(LOG, "TEXT %d %d %.*s\n", x, y, n, s); }
/* Breite etwa wie Times (URW Roman): grobe Zeichenklassen */
static inline word GrTextWidth(GStateHandle g, const char *s, word n)
{
    double w = 0;
    while (n--) {
        unsigned char c = (unsigned char) *s++;
        if (c && strchr("ijlrtfI.,;:!'-", c)) w += 0.30;
        else if (c == 'm' || c == 'w' || c == 'M' || c == 'W') w += 0.76;
        else if (c >= 'A' && c <= 'Z') w += 0.68;
        else if (c == ' ') w += 0.25;
        else w += 0.48;
    }
    return (word) (w * curFont + 0.5);
}

static inline void GrSaveState(GStateHandle g) { fprintf(LOG, "SAVE\n"); }
static inline void GrRestoreState(GStateHandle g) { fprintf(LOG, "RESTORE\n"); }
static inline void GrDestroyState(GStateHandle g) {}
static inline GStateHandle GrCreateState(word win) { return 2; }
static inline void GrApplyTranslation(GStateHandle g, WWFixedAsDWord x, WWFixedAsDWord y) { fprintf(LOG, "TRANS %f %f\n", (int32_t) x / 65536.0, (int32_t) y / 65536.0); }
static inline void GrApplyScale(GStateHandle g, WWFixedAsDWord x, WWFixedAsDWord y) { fprintf(LOG, "SCALE %f %f\n", (int32_t) x / 65536.0, (int32_t) y / 65536.0); }
static inline void GrSetTextMode(GStateHandle g, int set, int clr) { fprintf(LOG, "TMODE %d %d\n", set, clr); }
static inline void GrSetLineEnd(GStateHandle g, int e) {}
static inline void GrNewPage(GStateHandle g, int c) { fprintf(LOG, "NEWPAGE\n"); }

static inline GStateHandle mock_create_gstate(void) { return 1; }
typedef struct { sword R_left, R_top, R_right, R_bottom; } Rectangle;
/* Druck: Seitengroesse und Ausrichtung (wie in print.h) */
#define PO_PORTRAIT 0
#define PO_LANDSCAPE 1
typedef struct {
    dword PSR_width, PSR_height;
    union { word PL_paper; } PSR_layout;
    struct { word PCMP_left, PCMP_top, PCMP_right, PCMP_bottom; } PSR_margins;
} PageSizeReport;
extern int mockWinW, mockWinH;
static inline void GrGetMaskBounds(GStateHandle g, Rectangle *r) { r->R_left = mockMaskL; r->R_top = mockMaskT; r->R_right = mockMaskR; r->R_bottom = mockMaskB; }
static inline void GrGetWinBounds(GStateHandle g, Rectangle *r) { r->R_left = 0; r->R_top = 0; r->R_right = mockWinW - 1; r->R_bottom = mockWinH - 1; }
extern int invalCount;
static inline void GrInvalRect(GStateHandle g, sword l, sword t, sword r, sword b) { invalCount++; }
static int mockNoopCount;   /* Nachrichten an Oberflaechenobjekte (Abschnitt 24) */
static inline dword mock_noop(void) { mockNoopCount++; return 0; }
#define VUM_MANUAL 0
static inline dword TimerGetCount(void) { return mockTime; }
/* Abspiel-Zeitgeber messen (Abschnitt 22): Art und Zahl der
 * MSG_NC_TICK-Zeitgeber - Einmal-Zeitgeber mit Wiederanlauf
 * statt Dauer-Zeitgeber, der die Warteschlange fuellt. */
static int mockTickTimers;      /* gestellte Abspiel-Ticks */
static int mockTickTimerType;   /* zuletzt: ONE_SHOT/CONTINUAL */
static inline TimerHandle TimerStart(int t, optr o, word ticks, int m, word iv, word *id)
{ if (m == MSG_NC_TICK) { mockTickTimers++; mockTickTimerType = t; } return 1; }
static inline Boolean TimerStop(TimerHandle h, word id) { return TRUE; }
/* Tabellen als Chunks in einer Resource (mkharness.py, chunk_tables).
 * LMemDeref verlangt einen Lock und liefert eine Kopie, die mit dem letzten
 * MemUnlock verschwindet: Einen vergessenen Lock meldet der Pruefstand, einen
 * alten Zeiger der Address Sanitizer. */
#define MOCK_TABLES 1022                /* Handle aller Tabellen-Resourcen */
typedef struct { const void *data; long size; void *copy; long pad; } MockChunk;
#define MOCK_CHUNK_ATTR __attribute__((section("mockchunks"), used))
extern MockChunk __start_mockchunks[], __stop_mockchunks[];
static int memLocks[1024];
static inline Boolean MockIsChunk(optr o)
{ return (void *) o >= (void *) __start_mockchunks && (void *) o < (void *) __stop_mockchunks; }
static inline void *LMemDeref(optr o)
{
    MockChunk *c = (MockChunk *) o;
    if (!MockIsChunk(o)) return (void *) o;
    if (!memLocks[MOCK_TABLES]) { fprintf(stderr, "LMemDeref ohne MemLock!\n"); exit(2); }
    if (!c->copy) { c->copy = malloc(c->size); memcpy(c->copy, c->data, c->size); }
    return c->copy;
}
static inline MemHandle OptrToHandle(optr o) { return MockIsChunk(o) ? MOCK_TABLES : 1023; }
static inline void HelpSendHelpNotification(word t, const char *c, const char *f) {}
static word mockLayoutVersion;      /* toolLayoutFassung, 0: fehlt */
static inline Boolean InitFileReadInteger(const char *c, const char *k, word *w)
{ if (strcmp(k, "toolLayoutFassung") || !mockLayoutVersion) return TRUE; *w = mockLayoutVersion; return FALSE; }
static inline void InitFileWriteInteger(const char *c, const char *k, word v) { if (!strcmp(k, "toolLayoutFassung")) mockLayoutVersion = v; }
static inline void InitFileCommit(void) {}
/* Eintrag toolLayout der GEOS.INI */
static byte mockLayout[80]; static word mockLayoutSize;
static inline Boolean InitFileReadDataBuffer(const char *c, const char *k, void *b, word n, word *s)
{ if (!mockLayoutSize || mockLayoutSize > n) return TRUE; memcpy(b, mockLayout, mockLayoutSize); *s = mockLayoutSize; return FALSE; }
static inline void InitFileWriteData(const char *c, const char *k, const void *b, word n) { memcpy(mockLayout, b, n); mockLayoutSize = n; }

/* Speicherbloecke */
static char mockIsVM[1024];
static void *memTab[1024]; static word memSize[1024];
#define HF_SWAPABLE 0
#define HAF_ZERO_INIT 1
/* Belegungen messen (Abschnitt 22: Abspielliste ohne zweiten
 * Block, Schnappschuss-Spitze). */
static int mockAllocCalls;
static long mockAllocBytes;
static inline MemHandle MemAlloc(word size, int hf, int haf) { int i; mockAllocCalls++; mockAllocBytes += size; for (i = 1; i < MOCK_TABLES; i++) if (!memTab[i]) { memTab[i] = calloc(1, size ? size : 1); memSize[i] = size; return i; } return 0; }
static int mockMove;                 /* 1: ungelockte Bloecke wandern (wie im GEOS-Heap) */
static inline void *MemLock(MemHandle h)
{
    if (!h) return 0;
    if (mockMove && !memLocks[h] && memTab[h]) {
        void *n = malloc(memSize[h] ? memSize[h] : 1);
        memcpy(n, memTab[h], memSize[h] ? memSize[h] : 1);
        free(memTab[h]);
        memTab[h] = n;
    }
    memLocks[h]++;
    return memTab[h];
}
static inline void MemUnlock(MemHandle h)
{
    MockChunk *c;
    if (!h) return;
    memLocks[h]--;
    if (h == MOCK_TABLES && !memLocks[h])
        for (c = __start_mockchunks; c < __stop_mockchunks; c++) { free(c->copy); c->copy = 0; }
}
static inline MemHandle MemReAlloc(MemHandle h, word size, int haf) { if (memLocks[h] > (mockIsVM[h] ? 1 : 0)) { fprintf(stderr, "MemReAlloc: Block ist gelockt!\n"); exit(2); } memTab[h] = realloc(memTab[h], size ? size : 1); memSize[h] = size; return h; }
static inline void MemFree(MemHandle h) { if (memLocks[h]) { fprintf(stderr, "MemFree: Block ist gelockt!\n"); exit(2); } free(memTab[h]); memTab[h] = 0; }

/* Dateien */
#define FILE_ACCESS_R 0
#define FILE_ACCESS_W 1
#define FILE_DENY_W 0x20
#define FILE_DENY_RW 0x10
#define FILE_CREATE_TRUNCATE 0
#define FCF_NATIVE 0x8000
#define FILE_POS_START 0
#define FILE_POS_END 2
#define ERROR_FILE_NOT_FOUND 2
#define PATH_BUFFER_SIZE 256
#define FILE_LONGNAME_BUFFER_SIZE 36
static FILE *fileTab[8]; static int lastErr;
static inline FileHandle FileOpen(const char *n, int f) { char p[128]; int i; sprintf(p, "out/%s", n); for (i = 1; i < 8; i++) if (!fileTab[i]) { fileTab[i] = fopen(p, "rb+"); if (!fileTab[i]) fileTab[i] = fopen(p, "rb"); return fileTab[i] ? i : 0; } return 0; }
/* Dateityp der Zwischendatei: VMOpen (VMO_OPEN) nimmt wie der Kernel nur
 * Dateien, die VMOpen angelegt hat (Typ GFT_VM), keine aus FileCreate */
static int mockIsVMFile;
static inline FileHandle FileCreate(const char *n, int f, int a) { mockIsVMFile = 0; char p[128]; int i; sprintf(p, "out/%s", n); for (i = 1; i < 8; i++) if (!fileTab[i]) { fileTab[i] = fopen(p, "wb+"); return fileTab[i] ? i : 0; } return 0; }
static inline word FileRead(FileHandle h, void *b, word n, Boolean f) { return (word) fread(b, 1, n, fileTab[h]); }
static inline word FileWrite(FileHandle h, const void *b, word n, Boolean f) { return (word) fwrite(b, 1, n, fileTab[h]); }
static inline void FileTruncate(FileHandle h, dword n, Boolean e) { fflush(fileTab[h]); ftruncate(fileno(fileTab[h]), n); rewind(fileTab[h]); }
static inline word FileClose(FileHandle h, Boolean f) { fclose(fileTab[h]); fileTab[h] = 0; return 0; }
static inline dword FilePos(FileHandle h, dword p, int m) { fseek(fileTab[h], p, m == FILE_POS_END ? SEEK_END : SEEK_SET); return p; }
static inline dword FileSize(FileHandle h) { long p = ftell(fileTab[h]), n; fseek(fileTab[h], 0, SEEK_END); n = ftell(fileTab[h]); fseek(fileTab[h], p, SEEK_SET); return (dword) n; }
static inline word FileGetAttributes(const char *n) { char p[128]; FILE *f; sprintf(p, "out/%s", n); f = fopen(p, "rb"); lastErr = f ? 0 : ERROR_FILE_NOT_FOUND; if (f) fclose(f); return 0; }
static inline word ThreadGetError(void) { return lastErr; }
static inline void FilePushDir(void) {}
static inline void FilePopDir(void) {}
static inline DiskHandle FileSetCurrentPath(DiskHandle d, const char *p) { return 0; }
static inline dword mock_getsel(char *buf) { strcpy(buf, mockSelName); return 0; }
static inline word mock_gettext(char *buf) { strcpy(buf, mockSaveName); return strlen(buf); }

/* Meldungen */
#define CDT_QUESTION 0
#define CDT_WARNING 1
#define CDT_NOTIFICATION 2
#define CDT_ERROR 3
#define CDBF_DIALOG_TYPE_OFFSET 13
#define CDBF_INTERACTION_TYPE_OFFSET 9
#define GIT_NOTIFICATION 0
#define GIT_AFFIRMATION 5
#define IC_YES 8
static inline word UserStandardDialog(char *h, char *c, char *a2, char *a1, char *s, word f) { dlgCount++; printf("  [Meldung] %s %s\n", s, a1 ? a1 : ""); return IC_YES; }

/* Dateiauswahl */
#define GFSET_FILE 0
#define GFSEF_OPEN 0x2000
#define GFSEF_NO_ENTRIES 0x1000
#define GFSEF_ERROR 0x0800
#define GFS_GET_ENTRY_TYPE(A) (((A) & 0xc000) >> 14)

static inline word SoundAllocMusicNote(InstrumentPatch ip, word t, word f, word v, int dt, word d, MemHandle *mh) { *mh = 1; return 0; }
static inline word SoundReallocMusicNote(MemHandle mh, word f, word v, int dt, word d, InstrumentPatch ip, word t) { return 0; }
static inline word SoundPlayMusicNote(MemHandle mh, int p, word tempo, int fl) { fmNotes++; return 0; }
static inline word SoundStopMusicNote(MemHandle mh) { return 0; }
static inline void SoundFreeMusicNote(MemHandle mh) {}
static inline void SoundSampleDriverInfo(word *v, SoundDriverCapability *c) { *v = 1; }
static inline void SoundSynthDriverInfo(word *v, SupportedEnvelopeFormat *f, SoundDriverCapability *c) { *v = 6; }
static inline word SoundAllocSampleStream(MemHandle *mh) { *mh = 2; return 0; }
static inline word SoundEnableSampleStream(MemHandle mh, int p, word r, word m, word f) { return 0; }
static inline void SoundDisableSampleStream(MemHandle mh) {}
extern unsigned char capBuf[]; extern long capN, capMax;
static inline word SoundPlayToSampleStream(MemHandle mh, const word *s, word n, const SampleFormatDescription *f) { if (capN + n <= capMax) memcpy(capBuf + capN, s, n); capN += n; return 0; }
static inline void SoundFreeSampleStream(MemHandle mh) {}

typedef struct { byte DS_displayType; } DisplayScheme;
#define DT_DISP_CLASS 0x0f
#define DT_DISP_CLASS_OFFSET 0
#define DC_COLOR_8 3
#define DC_GRAY_8 4
#define DC_CF_RGB 5
#define CF_RELEASE 0x01
#define CF_REPEAT_PRESS 0x02
#define CF_FIRST_PRESS 0x04
#define CF_STATE_KEY 0x10
#define SS_LALT 0x80
#define SS_RALT 0x40
#define SS_LCTRL 0x20
#define SS_RCTRL 0x10

/* Notensatz: weitere Typen und Konstanten */
#define LE_BUTTCAP 0
#define TM_DRAW_BASE 0x08
#define TM_DRAW_BOTTOM 0x04
#define TM_DRAW_ACCENT 0x02
#define C_BLUE 1
#define C_GREEN 2
#define C_RED 4
#define C_LIGHT_GRAY 7
#define C_LIGHT_VIOLET 13
#define C_DARK_GRAY 8
#define C_LIGHT_BLUE 9
#define C_WHITE 15
#define MRVM_0_PERCENT 0
#define MRVM_25_PERCENT 0x3fff
#define MRVM_50_PERCENT 0x7fff
#define HAF_ZERO_INIT_ 1

/* GEOS-Dokument: eine VM-Datei mit einer Map (Bloecke = Speicherbloecke) */
typedef word VMBlockHandle;
#define MGIT_SIZE 0
static word mockVMMap;
static inline VMBlockHandle VMGetMapBlock(FileHandle f) { return mockVMMap; }
static inline void VMSetMapBlock(FileHandle f, VMBlockHandle b) { mockVMMap = b; }
/* VM-Bloecke: Kennungen wie in GEOS (0x2c, 0x38, ... in Schritten von 12) */
static inline VMBlockHandle VMAlloc(FileHandle f, word size, word id)
{
    word i;
    for (i = 0x2c; i < 1023; i += 12) if (!memTab[i]) {
        memTab[i] = calloc(1, size ? size : 1); memSize[i] = size; mockIsVM[i] = 1; return i;
    }
    return 0;
}
typedef struct { MemHandle mh; word size; word userId; } VMInfoStruct;
static inline Boolean VMInfo(FileHandle f, VMBlockHandle b, VMInfoStruct *vi)
{
    if (b >= 1024 || !memTab[b] || !mockIsVM[b]) return FALSE;
    vi->mh = b; vi->size = memSize[b]; vi->userId = 0;
    return TRUE;
}
static inline void *MemDeref(MemHandle h) { return memTab[h]; }
static inline void VMFree(FileHandle f, VMBlockHandle b) { MemFree(b); mockIsVM[b] = 0; }
static inline void *VMLock(FileHandle f, VMBlockHandle b, MemHandle *mh) { *mh = b; return MemLock(b); }
static inline void VMUnlock(MemHandle mh) { MemUnlock(mh); }
static inline void VMDirty(MemHandle mh) {}
static word memOther[1024];
#define MGIT_OTHER_INFO 77
static inline void MemModifyOtherInfo(MemHandle h, word v) { memOther[h] = v; }
static inline dword MemGetInfo(MemHandle h, int t) { return t == MGIT_OTHER_INFO ? memOther[h] : memSize[h]; }
typedef word TokenFlags;
#define TOKEN_CHARS(a, b, c, d) ((dword) (a) | ((dword) (b) << 8) | ((dword) (c) << 16) | ((dword) (d) << 24))
static inline Boolean TokenGetTokenInfo(dword t, word m, TokenFlags *f) { return TRUE; }
static inline void TokenDefineToken(dword t, word m, optr o, word f) {}
#define NullOptr 0
/* Dokument-Merkmale (gDocC.goh) */
#define GDA_READ_ONLY 0x8000
#define GDA_UNTITLED 0x0400
#define GDA_DIRTY 0x0200
#define GDA_SAVE_FAILED 0x0040
extern int mockDirty;

/* Grafik */
#define SDM_100 25
#define SDM_75 41
#define SDM_50 57
#define SDM_25 73
#define SDM_12_5 81
#define SDM_0 89
#define SDM_37_5 65
typedef struct { byte CQ_redOrIndex; byte CQ_info; byte CQ_green, CQ_blue; } ColorQuad;
static inline void GrSetLineMaskSys(GStateHandle g, word m) {}
#define MM_INVERT 4
#define MM_COPY 1
#define BI_DOUBLE_PRESS 0x40
#define UIFA_EXTEND 0x04
#define UIFA_ADJUST 0x08
static inline void GrSetAreaMaskSys(GStateHandle g, word m) { fprintf(LOG, "MASK %d\n", m); }
extern int mockInkResets; /* Ink-Zuruecksetzen zaehlen (Abspielen) */
static inline void GrSetMixMode(GStateHandle g, int m) { mockInkResets++; }
static inline void GrDrawRect(GStateHandle g, sword l, sword t, sword r, sword b) {}
#define C_YELLOW 14
#define C_LIGHT_GREEN 10

/* ---- Meldungen an die GEOS-Steuerungen und Zwischenablage ---- */
typedef word EventHandle;
typedef struct { word WWF_frac; sword WWF_int; } WWFixed;
typedef word VMFileHandle;
#ifndef HF_DYNAMIC
#define HF_DYNAMIC 0
#define HF_SHARABLE 0
#define HAF_STANDARD_NO_ERR 0
#endif
typedef struct { FontID NFC_fontID; byte NFC_diffs; } NotifyFontChange;
typedef struct { WWFixedAsDWord NPSC_pointSize; byte NPSC_diffs; } NotifyPointSizeChange;
typedef struct { TextStyle NTSC_styles; TextStyle NTSC_indeterminates; } NotifyTextStyleChange;
typedef struct { byte NSSC_selectionType, NSSC_clipboardableSelection, NSSC_selectAllAvailable,
                 NSSC_deleteableSelection, NSSC_pasteable; } NotifySelectStateChange;
#define SDT_TEXT 0
#define SDT_GRAPHICS 1
enum { GWNT_FONT_CHANGE = 1, GWNT_POINT_SIZE_CHANGE, GWNT_TEXT_STYLE_CHANGE, GWNT_SELECT_STATE_CHANGE };
#define GAGCNLT_APP_TARGET_NOTIFY_FONT_CHANGE 0x6818
#define GAGCNLT_APP_TARGET_NOTIFY_POINT_SIZE_CHANGE 0x681a
#define GAGCNLT_APP_TARGET_NOTIFY_TEXT_STYLE_CHANGE 0x6816
#define GAGCNLT_APP_TARGET_NOTIFY_SELECT_STATE_CHANGE 0x6804
#define MANUFACTURER_ID_GEOWORKS 0
static inline void MemInitRefCount(MemHandle h, word c) {}
/* letzte Meldungen (Test schaut nach) */
static NotifyFontChange mockNF;
static NotifyPointSizeChange mockNP;
static NotifyTextStyleChange mockNS;
static NotifySelectStateChange mockSel;
static int mockSelCount;
static inline void mock_notify(word type, MemHandle h)
{
    void *p = MemLock(h);
    switch (type) {
    case GWNT_FONT_CHANGE: mockNF = *(NotifyFontChange *) p; break;
    case GWNT_POINT_SIZE_CHANGE: mockNP = *(NotifyPointSizeChange *) p; break;
    case GWNT_TEXT_STYLE_CHANGE: mockNS = *(NotifyTextStyleChange *) p; break;
    case GWNT_SELECT_STATE_CHANGE: mockSel = *(NotifySelectStateChange *) p; mockSelCount++; break;
    }
    MemUnlock(h);
    MemFree(h);
}

typedef dword ClipboardItemFormatID;
typedef dword TransferBlockID;
typedef dword VMChain;
typedef struct { VMBlockHandle VMC_next; } VMChainLink;
#define TIF_NORMAL 0
#define CIF_TEXT 0
#define FormatIDFromManufacturerAndType(m, t) (((dword) (m) << 16) | (t))
#define BlockIDFromFileAndBlock(f, b) ((dword) (b))
#define VMCHAIN_GET_VM_BLOCK(c) ((VMBlockHandle) ((c) >> 16))
#define VMCHAIN_MAKE_FROM_VM_BLOCK(b) ((VMChain) (b) << 16)
#define TEXT_ADDRESS_PAST_END 0x00ffffffL
#define TCO_COPY 0
#define TCO_RETURN_NOTHING 1
typedef struct { char GT_chars[4]; word GT_manufID; } GeodeToken;
typedef struct { ClipboardItemFormatID CIFI_format; word CIFI_extra1, CIFI_extra2;
                 VMChain CIFI_vmChain; GeodeToken CIFI_renderer; } ClipboardItemFormatInfo;
typedef struct { optr CIH_owner; word CIH_flags; char CIH_name[33]; word CIH_formatCount;
                 optr CIH_sourceID; ClipboardItemFormatInfo CIH_formats[10]; dword CIH_reserved; } ClipboardItemHeader;
typedef struct { word CQA_numFormats; optr CQA_owner; TransferBlockID CQA_header; } ClipboardQueryArgs;
typedef struct { FileHandle CRA_file; VMChain CRA_data; word CRA_extra1, CRA_extra2; } ClipboardRequestArgs;

/* Zwischenablage zum Testen: Text als Puffer, Grafik als Kopfblock */
static char mockClipText[2048];
static word mockClipLen;
static int  mockClipKind;            /* 0 leer, 1 Text, 2 Grafik */
static VMBlockHandle mockClipHdr;
static dword mockClipFormat;         /* Format des angemeldeten Inhalts */
static inline FileHandle ClipboardGetClipboardFile(void) { return 7; }
static inline optr TextAllocClipboardObject(FileHandle f, word a, word b) { return (optr) "C"; }
static inline void TextFinishWithClipboardObject(optr o, word how, optr owner, const char *n)
{
    if (how == TCO_COPY) mockClipKind = 1;
}
static inline void mock_clip_set(const char *t, word len)
{
    if (len >= sizeof(mockClipText)) len = sizeof(mockClipText) - 1;
    memcpy(mockClipText, t, len);
    mockClipLen = len;
}
static inline word mock_clip_len(void) { return mockClipLen; }
static inline MemHandle mock_clip_block(void)
{
    MemHandle h = MemAlloc(mockClipLen + 1, 0, 0);
    char *p = (char *) MemLock(h);
    memcpy(p, mockClipText, mockClipLen);
    p[mockClipLen] = 0;
    MemUnlock(h);
    return h;
}
static inline void ClipboardQueryItem(word fl, ClipboardQueryArgs *q)
{
    q->CQA_numFormats = mockClipKind ? 1 : 0;
    q->CQA_owner = 0;
    q->CQA_header = mockClipKind;
}
static inline Boolean ClipboardTestItemFormat(TransferBlockID h, ClipboardItemFormatID f)
{
    return (h == 1 && f == FormatIDFromManufacturerAndType(MANUFACTURER_ID_GEOWORKS, CIF_TEXT)) ||
           (h == 2 && f == mockClipFormat);
}
static inline void ClipboardRequestItemFormat(ClipboardItemFormatID f, TransferBlockID h, ClipboardRequestArgs *r)
{
    MemHandle mh;
    ClipboardItemHeader *ch;
    r->CRA_file = 7;
    r->CRA_data = 0;
    if (h == 2) {
        ch = (ClipboardItemHeader *) VMLock(7, mockClipHdr, &mh);
        r->CRA_data = ch->CIH_formats[0].CIFI_vmChain;
        VMUnlock(mh);
    }
}
static inline void ClipboardDoneWithItem(TransferBlockID h) {}
static inline void ClipboardRegisterItem(TransferBlockID b, word fl)
{
    MemHandle mh;
    if (mockClipHdr) {                  /* der alte Inhalt wird frei, wie in GEOS */
        VMChain c = ((ClipboardItemHeader *) VMLock(7, mockClipHdr, &mh))->CIH_formats[0].CIFI_vmChain;
        VMUnlock(mh);
        VMFree(7, (VMBlockHandle) (c >> 16));
        VMFree(7, mockClipHdr);
    }
    mockClipHdr = (VMBlockHandle) b;
    mockClipFormat = ((ClipboardItemHeader *) VMLock(7, mockClipHdr, &mh))->CIH_formats[0].CIFI_format;
    VMUnlock(mh);
    mockClipKind = 2;
}
static inline void ClipboardAddToNotificationList(optr o) {}
static inline void ClipboardRemoveFromNotificationList(optr o) {}

/* Eigene Werkzeug-Gruppe (22.12.2026): Typen wie in
 * Objects/gCtrlC.goh, damit MSG_GEN_CONTROL_GET_INFO im
 * Host-Pruefstand laeuft und die Tabellen geprueft werden. */
typedef word ChunkHandle;
#define GCCF_IS_DIRECTLY_A_FEATURE 1
#define CCF_MARK_DIRTY 0x8000
#define CCO_LAST 0x7fff
#define VOF_GEOMETRY_INVALID 0x80
typedef struct {
    ChunkHandle GCCI_object;
    word GCCI_featureMask;
    byte GCCI_flags;
} GenControlChildInfo;
typedef struct {
    ChunkHandle GCFI_object;
    optr GCFI_name;
    word GCFI_flags;
} GenControlFeaturesInfo;
typedef struct {
    optr GCBI_controllerName;
    const char *GCBI_initFileKey;
    MemHandle GCBI_toolBlock;
    const GenControlChildInfo *GCBI_toolList;
    word GCBI_toolCount;
    const GenControlFeaturesInfo *GCBI_toolFeaturesList;
    word GCBI_toolFeaturesCount;
    word GCBI_toolFeatures;
} GenControlBuildInfo;
#define OptrToChunk(o) 0
#define TEMP_GEN_CONTROL_INSTANCE 0
typedef struct {
    MemHandle TGCI_toolBlock;
    word TGCI_toolboxFeatures;
} TempGenControlInstance;
static inline void *ObjVarFindData(optr o, word t)
{ (void)o; (void)t; return 0; }

/* ---- 2.0: grobj-Stubs fuer den Host-Pruefstand ---- */
typedef struct { byte HP_type; byte HP_data; } GraphicPattern;
#define PT_SOLID 0
#define CMT_CLOSEST 0
#define CIF_GROBJ 2
#define PEC_FORM_FEED 0
#define VMAF_FORCE_READ_WRITE 0
#define VMO_CREATE_TRUNCATE 4
#define VMO_OPEN 0
#define MSG_NC_FONT_SYNC 9999
#define MSG_NC_GFX_REDRAW 9998
typedef struct { word GADA_geoAttrs; word GADA_geoDimensionAttrs; } GeoAndDimensionAttrs;
#define VCGA_CUSTOM_MANAGE_CHILDREN 1
typedef struct { word PCPR_firstPage, PCPR_lastPage; } PCPageRange;
static inline void GrSetAreaColorMap(GStateHandle g, word m) {}
static inline void GrSetLineColorMap(GStateHandle g, word m) {}
static inline void GrSetTextColorMap(GStateHandle g, word m) {}
static inline void GrSetAreaPattern(GStateHandle g, GraphicPattern p) {}
static char mockVMName[64];
static inline FileHandle VMOpen(const char *n, word a, word b, word c)
{ FILE *f; if (b == VMO_OPEN && !mockIsVMFile) return 0;
  mockIsVMFile = 1; snprintf(mockVMName, sizeof(mockVMName), "out/%s", n);
  f = fopen(mockVMName, "ab"); if (f) fclose(f); return 9; }
static inline void VMUpdate(FileHandle f) {}
static inline void VMClose(FileHandle f, Boolean b)
{ FILE *fp = fopen(mockVMName, "wb");
  if (fp) { if (mockVMMap && memTab[mockVMMap])
              fwrite(memTab[mockVMMap], 1, memSize[mockVMMap], fp);
            else fputc(0, fp);
            fclose(fp); } }
static int mockGfxConverted, mockGfxTypes[16];
static word mockGfxChild[2];
/* Abspiel-Reparatur: Rechteck wie in GEOS, Zaehler fuer
 * Ebenen-Zeichnungen und das eine Objekt je Ebene, das der
 * GfxDrawLayer-Stub (mkharness.py) gegen den Ausschnitt
 * prueft - wie die echte Funktion in ngrobj.goc. */
typedef struct { sdword RD_left, RD_top, RD_right, RD_bottom; }
    RectDWord;
static int mockGfxDrawCalls;    /* GfxDrawLayer-Aufrufe */
static int mockGfxDrawn;        /* davon wirklich gezeichnet */
static sword mockGfxClip[4];    /* letzter Ausschnitt */
static RectDWord mockGfxObj[2]; /* Objekt je Ebene (Stub) */
/* Fehlerfix 22.12.2026: Markierung, Loeschen, Griffe und
 * Ansichtssprung. mockMakeVisible zaehlt, wie oft die
 * Ansicht zum Cursor rollen soll (MSG_GEN_VIEW_MAKE_RECT_
 * VISIBLE, in mkharness.py umgehaengt), mockSetDocBounds
 * die Dokumentgrenzen-Meldungen an die Ansicht. */
static word mockGfxSel;         /* markierte Grafikobjekte */
static int mockGfxDeleted;      /* GfxDeleteSel-Aufrufe */
static int mockMakeVisible;     /* Cursor sichtbar machen */
static int mockSetDocBounds;    /* Dokumentgrenzen gemeldet */
/* Redraw-Fix 22.12.2026: volle Neuzeichnungen (GfxInvalidateAll)
 * zaehlen. Ein Klick/Duplizieren/Verschieben darf genau eine
 * ausloesen, nicht zwei oder drei hintereinander. */
static int mockInvalidateAll;   /* GfxInvalidateAll-Aufrufe */
/* KR-16 (22.12.2026): Transferketten-Erzeugungen zaehlen.
 * Jeder Schnappschuss erzeugt je Ebene eine Kette; Anklicken
 * und Verschieben duerfen keine mehr erzeugen. */
static int mockTransferTake;
static inline void FileDelete(const char *n) { char p[128]; sprintf(p, "out/%s", n); remove(p); }
