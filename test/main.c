/* Pruefstand fuer den Notensatz: Eingabe per Tastatur und Maus, Satz
 * (Takte, Umbruch, Balken, Vorzeichen), Seiten als Bilder, Partitur
 * speichern/laden, MIDI schreiben, Abspielen mit Klang (WAV). */
#include <math.h>
#include "harness_gen.c"

FILE *LOG;
dword mockTime = 1000;
int mockMax, fmNotes, dlgCount, mockWinW = 616, mockWinH = 300, invalCount;
char mockSelName[64], mockSaveName[64];
unsigned char capBuf[11025 * 120];
long capN, capMax = sizeof capBuf;
static int fails;
int mockDirty;
/* Messwerte fuer die Flacker-Tests (Abschnitte 16/17): gefuellte
 * Flaeche, Zeichenbefehle und weiss geloeschte Flaeche. Damit wird
 * geprueft, dass ein Notenwechsel nur einen kleinen Ausschnitt neu
 * zeichnet und dabei nichts weiss loescht. mockMask* ist der
 * Zeichenbereich, den GrGetMaskBounds dem Programm meldet. */
long mockFillArea; int mockDrawCnt; long mockWhiteArea;
int mockInkResets;
sword mockMaskL = -30000, mockMaskT = -30000, mockMaskR = 30000, mockMaskB = 30000;

/* Punktgroesse fuer die Groessen-Steuerung */
static WWFixed WW(int pt) { WWFixed w; w.WWF_frac = 0; w.WWF_int = pt; return w; }

#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FEHLER: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* Taste druecken: Zeichen (Buchstabe, Ziffer ...) */
static void key(int ch)
{
    NContentClass_MSG_META_KBD_CHAR((CS_BSW << 8) | (byte) ch, CF_FIRST_PRESS, 0);
}

/* Steuertaste (Pfeile, Entf ...), wahlweise mit Umschalt */
static void ctl(int vc, int shift)
{
    NContentClass_MSG_META_KBD_CHAR((CS_CONTROL << 8) | vc,
                                    CF_FIRST_PRESS | (shift ? SS_LSHIFT << 8 : 0), 0);
}

/* Zeichen ohne Sonderbedeutung tippen (Text-Werkzeug) */
static void keys(const char *s)
{
    for (; *s; s++) key((byte) *s);
}

/* Tasten nacheinander; | nur zur Lesbarkeit, ^ und _ = Umschalt+Pfeil
 * hoch/runter (Oktave), > = naechste Notenzeile */
static void type(const char *s)
{
    for (; *s; s++) {
        if (*s == '|') continue;
        if (*s == '^') ctl(VC_UP, 1);
        else if (*s == '_') ctl(VC_DOWN, 1);
        else if (*s == '>') ctl(VC_NEXT, 0);
        else key((byte) *s);
    }
}

/* Seite pg als Bild (Massstab z: 1 = 72 dpi) */
static void snap(const char *name, int pg, double z, int screen)
{
    char p[256];
    sprintf(p, "out/%s.log", name);
    fclose(LOG);
    LOG = fopen(p, "w");
    fprintf(LOG, "SIZE %d %d\n", (int) (PageWidthPt() * z), (int) (PageHeightPt() * z));
    fprintf(LOG, "AREA 0 15 0 0\nFRECT 0 0 9999 9999\nSCALE %f %f\n", z / 8, z / 8);
    DrawPage(1, pg, screen, -32000, 32000, -32000, 32000);
    fclose(LOG);
    LOG = fopen("/dev/null", "w");
}

/* Bildschirmausschnitt ueber MSG_VIS_DRAW (prueft Seitenlage, Schatten) */
static void snapScreen(const char *name)
{
    char p[256];
    sprintf(p, "out/%s.log", name);
    fclose(LOG);
    LOG = fopen(p, "w");
    fprintf(LOG, "SIZE %d %d\n", DocumentWidth(), DocumentHeight() > 1300 ? 1300 : DocumentHeight());
    NScoreClass_MSG_VIS_DRAW(1);
    fclose(LOG);
    LOG = fopen("/dev/null", "w");
}

/* Ein Ereignis wie beim Abspielen uebermalen (ein Ausschnitt) */
static void drawEv(word s, word e)
{
    Boolean ch[MAX_PARTS];
    word oldEv[MAX_PARTS], newEv[MAX_PARTS];
    int i;
    for (i = 0; i < MAX_PARTS; i++) {
        ch[i] = (Boolean)(i == s);
        oldEv[i] = e;
        newEv[i] = 0xffff;
    }
    LockAll();
    DrawPlayChanges(1, ch, oldEv, newEv);
    UnlockAll();
}

static void run(dword ticks)
{
    dword i;
    for (i = 0; i < ticks; i++) {
        mockTime++;
        if (g_soundTimerPending) NProcessClass_MSG_NP_PUMP();
        if (sequenceTimer) NContentClass_MSG_NC_TICK();
    }
}

static void wav(const char *name, long from, long to)
{
    char p[256];
    FILE *f;
    long n = to - from;
    unsigned int v;
    if (to > capMax) to = capMax, n = to - from;
    sprintf(p, "out/%s.wav", name);
    f = fopen(p, "wb");
    fwrite("RIFF", 1, 4, f); v = 36 + n; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f);
    { unsigned short a[2] = { 1, 1 }; fwrite(a, 2, 2, f); }
    v = 11025; fwrite(&v, 4, 1, f); fwrite(&v, 4, 1, f);
    { unsigned short a[2] = { 1, 8 }; fwrite(a, 2, 2, f); }
    fwrite("data", 1, 4, f); v = n; fwrite(&v, 4, 1, f);
    fwrite(capBuf + from, 1, n, f);
    fclose(f);
}

static void newScore(byte preset, sbyte key_, byte num, byte den, byte pickup,
                     const char *title, const char *comp)
{
    g_inputDotted = 0;                  /* kann vom Zufallslauf davor an sein */
    NContentClass_MSG_NC_NEW();
    ApplyPreset(preset);
    g_scoreHeader.SH_key = key_;
    g_scoreHeader.SH_meterNum = num;
    g_scoreHeader.SH_meterDen = den;
    g_scoreHeader.SH_pickup = pickup;
    strcpy(g_scoreHeader.SH_title, title);
    strcpy(g_scoreHeader.SH_composer, comp);
    Changed(TRUE);
}

static NEvent *E(word s, word e) { return (NEvent *) memTab[g_staffEventsHandle[s]] + e; }

/* Partitur als Text (fuer Vergleiche beim MIDI-Import) */
static void
DumpScore(char *b, size_t max)
{
    word s, e, j;
    size_t n = 0;
    const NEvent *p;

    n += snprintf(b + n, max - n, "T%d K%d %d/%d A%d N%d P%d G%d F%d [%s|%s|%s] ", g_scoreHeader.SH_tempo, g_scoreHeader.SH_key,
                  g_scoreHeader.SH_meterNum, g_scoreHeader.SH_meterDen, g_scoreHeader.SH_pickup, g_scoreHeader.SH_staffCount, g_scoreHeader.SH_preset, g_scoreHeader.SH_staffSize, g_scoreHeader.SH_pageFormat,
                  g_scoreHeader.SH_title, g_scoreHeader.SH_composer, g_scoreText.rights);
    for (s = 0; s < MAX_PARTS && n < max - 200; s++) {
        if (PART_STAFF(s) >= g_scoreHeader.SH_staffCount || (PART_VOICE(s) && !g_staffEventCount[s])) continue;
        n += snprintf(b + n, max - n, "\n S%d c%d: ", s, g_scoreHeader.SH_clef[PART_STAFF(s)]);
        p = (const NEvent *) MemLock(g_staffEventsHandle[s]);
        for (e = 0; e < g_staffEventCount[s] && n < max - 100; e++, p++) {
            n += snprintf(b + n, max - n, "%d%s%s%s", p->NE_duration, (p->NE_flags & EF_DOT) ? "." : "",
                          (p->NE_flags & EF_REST) ? "r" : "", (p->NE_flags & EF_TIE) ? "~" : "");
            if (p->NE_flags & EF_TRI) n += snprintf(b + n, max - n, "t");
            if (p->NE_flags & EF_HIDDEN) n += snprintf(b + n, max - n, "h");
            for (j = 0; j < p->NE_count; j++) n += snprintf(b + n, max - n, ",%d%+d", p->NE_step[j], p->NE_alter[j]);
            n += snprintf(b + n, max - n, " ");
        }
        MemUnlock(g_staffEventsHandle[s]);
        if (!PART_VOICE(s) && g_lyricsLength[s]) {
            char *l = (char *) MemLock(g_lyricsHandle[s]);
            n += snprintf(b + n, max - n, " L:%.*s", (int) (g_lyricsLength[s] < 300 ? g_lyricsLength[s] : 300), l);
            MemUnlock(g_lyricsHandle[s]);
        }
    }
}

/* MIDI-Datei name einlesen; Rueckgabe des Imports */
static word
ImportMid(const char *name)
{
    FileHandle fh = FileOpen(name, 0);
    word err;
    if (!fh) return 0xffff;
    err = NContentClass_MSG_NC_IMPORT_MIDI(fh);
    FileClose(fh, 0);
    return err;
}

int main(void)
{
    word s, e;
    FileHandle fh;
    long c0;

    LOG = fopen("/dev/null", "w");
    NProcessClass_MSG_GEN_PROCESS_OPEN_APPLICATION();
    settingPreview = 0;
    mockMove = getenv("NS_MOVE") != 0;
    if (getenv("NS_SNAP")) {            /* Dokument-Inhalt laden (Fehlersuche) */
        FILE *f = fopen(getenv("NS_SNAP"), "rb");
        MemHandle h = MemAlloc(65000, 0, 0);
        long n = fread(MemLock(h), 1, 65000, f);
        MemUnlock(h);
        fclose(f);
        printf("geladen %ld Byte: %d\n", n, NContentClass_MSG_NC_DOC_UNPACK(h));
        printf("Zeilen %d, Ereignisse %d %d, Grafik %d, Systeme %d, Seiten %d\n",
               g_scoreHeader.SH_staffCount, g_staffEventCount[0], g_scoreHeader.SH_staffCount > 1 ? g_staffEventCount[1] : 0, mockGfxConverted, g_layoutSystemCount, g_pageCount);
        snap("99-dok", 0, 1.0, TRUE);
        snapScreen("99-dok-schirm");
        return 0;
    }
    CHECK(g_layoutSystemCount == 1 && g_pageCount == 1, "Start: leere Partitur nicht gesetzt (%d Systeme)", g_layoutSystemCount);
    snap("00-start", 0, 1.0, TRUE);

    /* ---------- 1. Alle meine Entchen: Eingabe, Oktavwahl, Takte ---------- */
    newScore(PR_TREBLE, 0, 4, 4, 0, "Alle meine Entchen", "Volkslied");
    type("4cdef2gg|4aaaa1g|4aaaa1g|4ffff2ee|4dddd1c");
    CHECK(g_staffEventCount[0] == 27, "Entchen: %d Ereignisse statt 27", g_staffEventCount[0]);
    CHECK(E(0, 0)->NE_step[0] == 0 && E(0, 4)->NE_step[0] == 4 && E(0, 6)->NE_step[0] == 5,
          "Entchen: Tonhoehen c' g' a' falsch (%d %d %d)", E(0, 0)->NE_step[0], E(0, 4)->NE_step[0], E(0, 6)->NE_step[0]);
    CHECK(E(0, 4)->NE_duration == DU_2 && E(0, 10)->NE_duration == DU_1, "Entchen: Notenwerte falsch");
    LockAll();
    {
        int bars = 0;
        word c;
        for (c = 0; c < g_layoutColumnCount; c++) if (g_layoutColumns[c].CO_kind == COL_BAR) bars++;
        CHECK(bars == 9, "Entchen: %d Taktstriche statt 9", bars);
    }
    UnlockAll();
    snap("01-entchen", 0, 1.5, TRUE);
    fh = FileCreate("ENTCHEN.NOT", 0, 0);
    CHECK(NContentClass_MSG_NC_WRITE_FILE(fh), "Entchen: Speichern fehlgeschlagen");
    FileClose(fh, 0);

    /* ---------- 2. Klavier, G-Dur 3/4: Menuett (BWV Anh. 114) ---------- */
    newScore(PR_PIANO, 1, 3, 4, 0, "Menuett in G", "J. S. Bach zugeschrieben");
    type("4d^8g_ahc|4dg_g|4e^8cdef|4gg_g|4c8dcha|4h8chag|4f8gahg|2a.");
    CHECK(E(0, 0)->NE_step[0] == 8 && E(0, 1)->NE_step[0] == 4, "Menuett: d'' g' falsch (%d %d)",
          E(0, 0)->NE_step[0], E(0, 1)->NE_step[0]);
    CHECK(E(0, 12)->NE_step[0] == 10 && E(0, 12)->NE_alter[0] == 1, "Menuett: fis'' falsch");
    CHECK(E(0, g_staffEventCount[0] - 1)->NE_duration == DU_2 && (E(0, g_staffEventCount[0] - 1)->NE_flags & EF_DOT), "Menuett: a' nicht punktiert");
    type(">2g^4a|2h.|2c.|2h.|2a.|2g.|4d^hg|2d^.");
    ctl(VC_LEFT, 1);                        /* letzte Note markieren */
    key('G');                               /* Akkordton (Umschalt) dazu */
    ctl(VC_END, 0);
    ctl(VC_PREVIOUS, 0);                    /* zurueck nach oben */
    snap("02-menuett", 0, 1.5, TRUE);
    CHECK(E(1, 0)->NE_step[0] == -3 && E(1, 2)->NE_step[0] == -1, "Bass: erstes g falsch (%d)", E(1, 0)->NE_step[0]);
    {
        word t = 0;
        for (e = 0; e < g_staffEventCount[1]; e++) if (E(1, e)->NE_count == 2) t++;
        CHECK(t == 1, "Menuett: %d Akkorde statt 1", t);
    }
    CHECK(g_curPart == 0, "Bild hoch: Cursor nicht oben");

    /* Maus: auf die erste Note der oberen Zeile klicken -> markiert */
    LockAll();
    {
        sword x = DOC_M + ColumnX(0, 0) / UNITS_PER_POINT;
        sword y = PageTop(0) + (g_layoutSystems[0].SY_staffY[0] + g_staffLineSpacing * 4 - (2 - 2) * g_staffLineSpacing / 2 - g_staffLineSpacing) / UNITS_PER_POINT;
        MouseReturnParams r;
        UnlockAll();
        NScoreClass_MSG_META_START_SELECT(x, y, 0, &r);
        CHECK(g_curPart == 0 && g_selectedEvent == 0, "Maus: erste Note nicht markiert (Zeile %d, sel %d)", g_curPart, g_selectedEvent);
        key('2');                           /* markierte Note wird Halbe */
        CHECK(E(0, 0)->NE_duration == DU_2, "Maus+2: Notenwert nicht geaendert");
        NProcessClass_MSG_NC_UNDO();
        CHECK(E(0, 0)->NE_duration == DU_4, "Rueckgaengig ging nicht");
        SetInputDur(DU_4);
    }
    snap("02b-menuett-markiert", 0, 1.5, TRUE);
    snapScreen("05b-menuett-bildschirm");

    /* speichern, neu, laden: gleich? */
    fh = FileCreate("MENUETT.NOT", 0, 0);
    CHECK(NContentClass_MSG_NC_WRITE_FILE(fh), "Speichern fehlgeschlagen");
    FileClose(fh, 0);
    fh = FileCreate("MENUETT.MID", 0, 0);
    CHECK(NContentClass_MSG_NC_WRITE_MIDI(fh), "MIDI fehlgeschlagen");
    FileClose(fh, 0);
    {
        word n0 = g_staffEventCount[0], n1 = g_staffEventCount[1];
        NEvent a = *E(0, 3);
        NContentClass_MSG_NC_NEW();
        fh = FileOpen("MENUETT.NOT", 0);
        CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK, "Laden fehlgeschlagen");
        FileClose(fh, 0);
        CHECK(g_staffEventCount[0] == n0 && g_staffEventCount[1] == n1 && !memcmp(&a, E(0, 3), sizeof a) &&
              g_scoreHeader.SH_key == 1 && g_scoreHeader.SH_meterNum == 3 && !strcmp(g_scoreHeader.SH_title, "Menuett in G"),
              "Geladene Partitur weicht ab");
    }
    /* Abspielen mit Klang */
    settingPreview = 0;
    c0 = capN;
    StartPlay(FALSE);
    CHECK(g_playing && playEventCount > 50, "Abspielen startet nicht (%d Ereignisse)", playEventCount);
    run(60 * 3);
    snap("02c-menuett-wiedergabe", 0, 1.5, TRUE);
    run(60 * 30);
    CHECK(!g_playing, "Wiedergabe endet nicht");
    wav("menuett", c0, capN);
    printf("Menuett: %ld Abtastwerte Klang (%.1f s), %d Abspiel-Ereignisse\n",
           capN - c0, (capN - c0) / 11025.0, playEventCount);

    /* ---------- 2b. Schleife (2.4, nloop.goc) ---------- */
    {
        word  i, last = 0xffff, n = 0, seen[64];
        dword at[64];
        newScore(PR_TREBLE, 0, 4, 4, 0, "Schleife", "");
        g_scoreHeader.SH_tempo = 107;              /* krumme Zeiten: Rest pruefen */
        type("4cdefgabccdefgabc");              /* 4 Takte */
        CHECK(LoopSet(400, 200) && g_loopFrom == 192 && g_loopTo == 576, "Schleife: Takte 2-3");
        LoopToggle(0);
        CHECK(g_loopFrom == 0 && g_loopTo == 576, "Schleife: nach vorn erweitern");
        LoopToggle(700);
        CHECK(g_loopFrom == 0 && g_loopTo == 768, "Schleife: nach hinten erweitern");
        LoopToggle(200);
        CHECK(!g_loopActive, "Schleife: aufheben");
        CHECK(LoopSet(99999, 99999) && g_loopFrom == 576 && g_loopTo == 768, "Schleife: hinter dem Ende");
        /* ueberstreichen: erste Note Takt 2 bis letzte Note Takt 3 */
        {
            sword x0, x1, y;
            LockAll();
            x0 = PageLeft(0) + ColumnX(0, 192) / UNITS_PER_POINT + 1;
            x1 = PageLeft(0) + ColumnX(0, 528) / UNITS_PER_POINT + 1;
            y = PageTop(0) + g_layoutSystems[0].SY_staffY[0] / UNITS_PER_POINT;
            UnlockAll();
            CHECK(!LoopDrag(x0, y, x0 + 5, y), "Schleife: verwackelter Klick");
            CHECK(!LoopDrag(x0, y + 500, x1, y + 500), "Schleife: neben den Noten");
            CHECK(LoopDrag(x0, y, x1, y + 20) && g_loopFrom == 192 && g_loopTo == 576, "Schleife: Zug");
            CHECK(LoopDrag(x1, y + 20, x0, y) && g_loopFrom == 192 && g_loopTo == 576, "Schleife: Zug zurueck");
        }
        StartPlay(FALSE);
        CHECK(g_playing && playEventCount == 16, "Schleife: %d Eintraege", playEventCount);
        for (i = 0; i < 60 * 60 && n < 40; i++) {
            run(1);
            if (g_playingEventPerPart[0] != last) {
                last = g_playingEventPerPart[0];
                at[n] = mockTime;
                seen[n++] = last;
            }
        }
        CHECK(n == 40 && g_playing, "Schleife endet (%d Noten)", n);
        for (i = 0; i < n; i++) CHECK(seen[i] == 4 + i % 8, "Schleife: Note %d ist %d", i, seen[i]);
        /* 4 Durchgaenge zu 8 Vierteln bei Tempo 107 */
        CHECK(n == 40 && at[32] - at[0] >= 1074 && at[32] - at[0] <= 1080, "Schleife: Takt laeuft weg (%lu)",
              (unsigned long) (at[32] - at[0]));
        printf("   Schleife: 32 Viertel in %lu Uhr-Ticks (soll 1076,6)\n", (unsigned long) (at[32] - at[0]));
        StopPlay();
        /* F6 spielt normal bis zum Schluss */
        g_curPos = 0;
        StartPlay(TRUE);
        CHECK(playEventCount == 32, "Schleife: F6 spielt %d Eintraege", playEventCount);
        StopPlay();
        /* Takte loeschen, auf die sie zeigt */
        g_staffEventCount[0] = 6;
        Relayout();
        CHECK(g_loopActive && g_loopFrom == 192 && g_loopTo == 384, "Schleife: gekuerzt");
        g_staffEventCount[0] = 3;
        Relayout();
        CHECK(!g_loopActive, "Schleife: Takte sind weg");
        /* mit Auftakt */
        newScore(PR_TREBLE, 0, 4, 4, 2, "Auftakt", "");
        type("4cdefgabcc");
        Relayout();
        CHECK(LoopSet(0, 0) && g_loopFrom == 0 && g_loopTo == NextBar(0), "Schleife: Auftakt");
        LoopClear();
    }

    /* ---------- 2c. Vortragszeichen (2.5, nexpr.goc) ---------- */
    {
        Mark m; DynState d; word i; dword tt;
#define EX(s, e, f) (MarkGet(s, e, &m), m.MK_expr |= (byte) (f), MarkPut(s, e, &m))
#define XP(s, e)    (MarkGet(s, e, &m), m.MK_expr)
#define DY(n)       ((n) << MX_DYN_SHIFT)
        newScore(PR_TREBLE, 0, 4, 4, 0, "Vortrag", "");
        type("4cdefgabccdefgabc");
        /* Bogen mit S: Anfang, Ende, wieder weg; nie zwei ineinander */
        CHECK(SlurToggle(0, 2) == SLT_STARTED && SlurOpen(0), "Bogen beginnt nicht");
        CHECK(SlurToggle(0, 5) == SLT_CLOSED && !SlurOpen(0) && XP(0, 5) == MX_SLUREND, "Bogen endet nicht");
        CHECK(SlurToggle(0, 7) == SLT_STARTED && SlurToggle(0, 9) == SLT_CLOSED, "zweiter Bogen");
        LockAll();
        CHECK(SlurEnd(0, 2) == 5 && SlurEnd(0, 7) == 9 && SlurBefore(0, 7) == 2, "Bogenenden");
        UnlockAll();
        /* Loeschen im Bogen, am Anfang, am Ende */
        Changed(TRUE);
        DeleteEvent(3); LockAll(); CHECK(SlurEnd(0, 2) == 4 && SlurEnd(0, 6) == 8, "Bogen nach Loeschen in der Mitte"); UnlockAll();
        DeleteEvent(2); LockAll(); CHECK(SlurEnd(0, 2) == 3, "Bogen nach Loeschen am Anfang"); UnlockAll();
        DeleteEvent(3);
        CHECK(!(XP(0, 2) & (MX_SLUR | MX_SLUREND)), "Bogen ueber einer Note");
        LockAll(); CHECK(SlurEnd(0, 4) == 6, "zweiter Bogen verschoben"); UnlockAll();
        DoUndo(); Changed(FALSE);
        LockAll(); CHECK(SlurEnd(0, 2) == 3, "Bogen nach Rueckgaengig"); UnlockAll();
        CHECK(SlurToggle(0, 3) == SLT_REMOVED && !XP(0, 2) && !XP(0, 3), "Bogen entfernen");
        /* Lautstaerke: p, Gabel bis f, sfz, ohne Zeichen davor */
        newScore(PR_TREBLE, 0, 4, 4, 0, "Vortrag", "");
        type("4cdefgabccdefgabc");
        LockAll(); DynStart(&d, 0, 90); CHECK(DynAt(&d, 0) == 90, "ohne Zeichen"); UnlockAll();
        EX(0, 2, DY(2)); EX(0, 4, MX_CRESC); EX(0, 8, DY(5)); EX(0, 10, DY(DYN_SFZ)); EX(0, 12, MX_DIM);
        LockAll();
        DynStart(&d, 0, 90);
        { static const byte want[16] = { 90, 90, 54, 54, 54, 65, 76, 87, 98, 98, 118, 98, 98, 93, 88, 83 };
          for (i = 0; i < 16; i++) CHECK(DynAt(&d, i * 48L) == want[i], "Staerke %d: %d statt %d", i, DynAt(&d, i * 48L), want[i]);
          CHECK(DynAt(&d, 240) == 65, "Staerke nach Ruecksprung"); }
        UnlockAll();
        /* leiser werden, dann f: erst leiser, am Zeichen der Sprung */
        EX(0, 4, 0); MarkGet(0, 4, &m); m.MK_expr = MX_DIM; MarkPut(0, 4, &m);
        LockAll(); DynStart(&d, 0, 90);
        CHECK(DynAt(&d, 7 * 48L) == 39 && DynAt(&d, 8 * 48L) == 98, "Gabel gegen die Richtung: %d", DynAt(&d, 7 * 48L));
        UnlockAll();
        MarkGet(0, 4, &m); m.MK_expr = MX_CRESC; MarkPut(0, 4, &m);
        LockAll();
        UnlockAll();
        /* Abspielliste und MIDI tragen die Staerke; Rundreise */
        BuildPlay(0, 0);
        { PEvent *p = (PEvent *) MemLock(playListHandle); word on = 0; byte v[16];
          for (i = 0; i < playEventCount; i++) if (p[i].PE_status == EV_ON && on < 16) v[on++] = p[i].PE_velocity;
          MemUnlock(playListHandle);
          CHECK(on == 16 && v[0] == 90 && v[2] == 54 && v[8] == 98 && v[10] == 118, "Abspielliste: Staerke"); }
        { FileHandle fh; char before[8000], after[8000];
          DumpScore(before, sizeof(before));
          fh = FileCreate("VORTRAG.MID", 0, 0); CHECK(NContentClass_MSG_NC_WRITE_MIDI(fh), "MIDI"); FileClose(fh, 0);
          NContentClass_MSG_NC_NEW();
          fh = FileOpen("VORTRAG.MID", 0); CHECK(NContentClass_MSG_NC_IMPORT_MIDI(fh) == FERR_OK, "MIDI lesen"); FileClose(fh, 0);
          DumpScore(after, sizeof(after));
          CHECK(XP(0, 2) == DY(2) && XP(0, 4) == MX_CRESC && XP(0, 10) == DY(7), "MIDI-Rundreise der Zeichen");
          fh = FileCreate("VORTRAG.NOT", 0, 0); CHECK(NContentClass_MSG_NC_WRITE_FILE(fh), "NOT"); FileClose(fh, 0);
          NContentClass_MSG_NC_NEW(); CHECK(!g_markCount, "Neu");
          fh = FileOpen("VORTRAG.NOT", 0); CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK, "NOT lesen"); FileClose(fh, 0);
          CHECK(XP(0, 2) == DY(2) && XP(0, 4) == MX_CRESC && XP(0, 8) == DY(5), "NOT-Rundreise der Zeichen"); }
        /* Klavier: linke Hand ohne eigene Zeichen folgt der rechten */
        newScore(PR_PIANO, 1, 4, 4, 0, "Vortragszeichen", "Probe");
        type("4gahcdefg2gdb8gahcdcha1g8gahcdefg4edch4agfe");
        ctl(VC_NEXT, 0);
        type("2gd2eh1g2cd1g2gd1c2dg");
        for (i = 0; i < 2; i++) {
            word n = g_staffEventCount[i], k;
            for (k = 0; k + 3 < n; k += 5 - i) { SlurToggle(i, k); SlurToggle(i, k + 3 - i); }
        }
        EX(0, 0, DY(2)); EX(0, 2, MX_CRESC); EX(0, 6, DY(5)); EX(0, 10, MX_FERMATA); EX(0, 13, MX_DIM); EX(0, 21, DY(1));
        EX(0, 24, MX_CRESC); EX(0, 28, DY(7)); EX(0, g_staffEventCount[0] - 1, MX_FERMATA | DY(6));
        strcpy(m.MK_chord, "Am7"); MarkGet(0, 10, &m); strcpy(m.MK_chord, "Am7"); MarkPut(0, 10, &m);
        Relayout();
        LockAll();
        DynStart(&d, 1, 90); CHECK(d.DS_staff == 0 && DynAt(&d, 0) == 54, "linke Hand folgt nicht");
        for (tt = 0; tt < 2000; tt += 24) { byte v = DynAt(&d, tt); CHECK(v >= 30 && v <= 120, "Staerke %d", v); }
        UnlockAll();
        snap("02d-vortrag-klavier", 0, 2, TRUE);
        /* Lied mit Text: Lautstaerke ueber der Zeile, Bogen ueber mehrere Zeilen */
        newScore(PR_TREBLE, -1, 4, 4, 0, "Lied mit Boegen", "Probe");
        for (i = 0; i < 6; i++) type("4fgab8cdef4fc2a4gf");
        LyricsSet(0, "Al le Vo gel sind schon da al le Vo gel al le", 45);
        for (i = 0; i + 4 < g_staffEventCount[0]; i += 6) { SlurToggle(0, i); SlurToggle(0, i + 3 + (i == 24 ? 2 : 0)); }
        EX(0, 1, DY(4)); EX(0, 5, MX_CRESC); EX(0, 9, MX_FERMATA); EX(0, 20, DY(5)); EX(0, 22, MX_DIM); EX(0, 50, DY(3)); EX(0, 3, MX_FERMATA);
        SlurToggle(0, 60);
        Relayout();
        snap("02e-vortrag-lied", 0, 2, TRUE);
    }

    /* ---------- 3. Choral, F-Dur, Auftakt, Chor SATB ---------- */
    newScore(PR_CHOIR, -1, 4, 4, 2, "Lobe den Herren", "Stralsund 1665");
    g_scoreHeader.SH_meterNum = 3;  g_scoreHeader.SH_pickup = 0;          /* 3/4 ohne Auftakt */
    Changed(TRUE);
    type("2f4f|2c4a|4g.8f4e|2d4c|2d4e|2f4g|4e.8d4e|2f.");
    ctl(VC_NEXT, 0);
    type("2c4c|2c4c|4ccc|4hcc|4cch|2c4c|4chc|2c.");
    ctl(VC_NEXT, 0);
    type("2a4a|2g4f|4efg|2f4e|2f4g|2a4c|4gfg|2a.");
    ctl(VC_NEXT, 0);
    type("2f4f|2e4f|4cdc|2d4a|2b4g|2f4e|4ccc|2f_.");
    snap("03-choral", 0, 1.5, TRUE);

    /* ---------- 4. Lange Partitur: mehrere Seiten ---------- */
    newScore(PR_PIANO, -3, 6, 8, 1, "Etude in Es", "Test");
    for (e = 0; e < 60; e++) type("8egbgbg");
    ctl(VC_NEXT, 0);
    for (e = 0; e < 60; e++) type("4e.8eb");
    printf("Etude: %d Systeme, %d Seiten\n", g_layoutSystemCount, g_pageCount);
    CHECK(g_pageCount >= 2, "Etude: nur %d Seite", g_pageCount);
    snap("04-etude-s1", 0, 1.0, FALSE);
    snap("04-etude-s2", 1, 1.0, FALSE);
    snapScreen("05-bildschirm");

    /* ---------- 5. Vorzeichen-Regeln, Pausen, 32tel, Hilfslinien ---------- */
    newScore(PR_TREBLE, 2, 4, 4, 0, "Vorzeichen und Pausen", "");
    type("4f");                             /* fis durch Tonart: kein Zeichen */
    type("=");                              /* f: Aufloesung */
    type("4f");                             /* wieder fis -> Kreuz noetig */
    type("8c-c");                           /* c-b? c (cis in D-Dur), dann ces */
    type("|1 |2 4 8 6 3 3 |");
    type("3cdefgahc|2.c");
    type("|4");
    key('a'); ctl(VC_UP, 1); ctl(VC_UP, 1); /* a''' */
    type("4"); key('c'); ctl(VC_DOWN, 1); ctl(VC_DOWN, 1); ctl(VC_DOWN, 1);
    type("4"); key('e'); key('G'); key('H'); key('D');   /* Akkord mit Sekunden */
    type("4ce"); key('#'); key('#');        /* eisis */
    snap("06-vorzeichen", 0, 2.0, TRUE);

    /* ---------- 6. Maus: Noten setzen, Akkord, Bass-Zeile ---------- */
    newScore(PR_PIANO, 0, 4, 4, 0, "", "");
    g_mouseMode = MM_NOTE;
    {
        MouseReturnParams r;
        sword top, x;
        LockAll();
        top = g_layoutSystems[0].SY_staffY[0];
        x = DOC_M + (g_layoutColumns[0].CO_x) / UNITS_PER_POINT;
        UnlockAll();
        /* auf die mittlere Linie (h') der oberen Zeile */
        NScoreClass_MSG_META_START_SELECT(x, PageTop(0) + (top + g_staffLineSpacing * 2) / UNITS_PER_POINT, 0, &r);
        CHECK(g_staffEventCount[0] == 1 && E(0, 0)->NE_step[0] == 6, "Maus: h' nicht gesetzt (%d, %d)", g_staffEventCount[0], E(0, 0)->NE_step[0]);
        /* auf den Kopf geklickt, aber zwei Stufen hoeher (d''): Akkordton */
        LockAll();
        x = DOC_M + ColumnX(0, 0) / UNITS_PER_POINT;
        UnlockAll();
        NScoreClass_MSG_META_START_SELECT(x, PageTop(0) + (top + g_staffLineSpacing) / UNITS_PER_POINT, 0, &r);
        CHECK(g_staffEventCount[0] == 1 && E(0, 0)->NE_count == 2 && E(0, 0)->NE_step[1] == 8,
              "Maus: Akkordton d'' fehlt (n=%d)", E(0, 0)->NE_count);
        /* untere Zeile: oberste Linie im Bassschluessel = a */
        LockAll();
        top = g_layoutSystems[0].SY_staffY[1];
        x = DOC_M + (g_layoutColumns[g_layoutColumnCount - 1].CO_x + g_staffLineSpacing * 3) / UNITS_PER_POINT;
        UnlockAll();
        NScoreClass_MSG_META_START_SELECT(x, PageTop(0) + top / UNITS_PER_POINT, 0, &r);
        CHECK(g_staffEventCount[1] == 1 && E(1, 0)->NE_step[0] == -2, "Maus: a in der Bass-Zeile fehlt (%d)", g_staffEventCount[1]);
    }
    g_mouseMode = MM_POINTER;
    /* Loeschen und Rueckgaengig */
    ctl(VC_PREVIOUS, 0);
    ctl(VC_HOME, 0);
    ctl(VC_DEL, 0);
    CHECK(g_staffEventCount[0] == 0, "Entf: Note nicht geloescht");
    NProcessClass_MSG_NC_UNDO();
    CHECK(g_staffEventCount[0] == 1 && E(0, 0)->NE_count == 2, "Rueckgaengig nach Entf");
    snap("07-maus", 0, 1.5, TRUE);

    /* ---------- 7. Liedtext: zwei Strophen, Kopfzeilen, Rechte ---------- */
    newScore(PR_TREBLE, 0, 4, 4, 0, "Alle meine Entchen", "Melodie: Volkslied");
    strcpy(g_scoreText.subtitle, "Kinderlied");
    strcpy(g_scoreText.lyricist, "Text: volkst\237mlich");
    strcpy(g_scoreText.rights, "Gemeinfrei - Satz: Notensatz f\237r FreeGEOS");
    type("4cdef2gg|4aaaa1g|4aaaa1g|4ffff2ee|4dddd1c");
    {
        static const char t[] =
            "Al-le mei-ne Ent-chen schwim-men auf dem See, schwim-men auf dem See,"
            " K\232pf-chen in das Was-ser, Schw\212nz-chen in die H\232h.\r"
            "Al-le mei-ne T\212ub-chen sit-zen auf dem Dach, sit-zen auf dem Dach,"
            " flie-gen durch die L\237f-te, ma-chen gro-\247en Krach.\r\r";
        sword h0;
        LockAll();
        h0 = g_layoutSystems[0].SY_bottom - g_layoutSystems[0].SY_top;
        UnlockAll();
        CHECK(LyricsSet(0, t, strlen(t)), "Liedtext: LyricsSet fehlgeschlagen");
        Changed(TRUE);
        LockAll();
        CHECK(g_verseCount[0] == 2, "Liedtext: %d Strophen statt 2", g_verseCount[0]);
        CHECK(g_layoutSystems[0].SY_bottom - g_layoutSystems[0].SY_top > h0 + 2 * LyricsLineHeight(),
              "Liedtext: kein Platz unter den Noten (%d -> %d)", h0, g_layoutSystems[0].SY_bottom - g_layoutSystems[0].SY_top);
        CHECK(g_layoutSystems[0].SY_lyricsY[0] > g_layoutSystems[0].SY_staffY[0] + g_staffLineSpacing * 4, "Liedtext: Lage falsch");
        /* keine zwei Silben einer Strophe ueberlappen (Schaetzbreite) */
        {
            word v, e, len, i, ov = 0;
            byte sf;
            const char *lp, *sy;
            for (v = 0; v < 2; v++) {
                sword px = -32000;
                word psys = 0xffff;
                lp = VerseStart(0, v);
                for (e = 0; e < g_staffEventCount[0]; e++) {
                    sword x, w;
                    if (!LyricSlot(0, e)) continue;
                    sy = NextSyllable(&lp, &len, &sf);
                    if (!sy || (sf & SY_SKIP)) continue;
                    for (i = 0; i < g_layoutSystemCount && !(ONSET(0, e) >= g_layoutSystems[i].SY_start && ONSET(0, e) < g_layoutSystems[i].SY_end); i++) ;
                    x = ColumnX(i, ONSET(0, e));
                    w = SyllableWidth(sy, len, LyricsPointSize());
                    if (i == psys && x - w / 2 < px) ov++;
                    px = x + w / 2;
                    psys = i;
                }
            }
            CHECK(ov == 0, "Liedtext: %d Silben ueberlappen", ov);
        }
        UnlockAll();
        snap("08-liedtext", 0, 1.5, FALSE);
        /* speichern und laden */
        fh = FileCreate("ENTCHENT.NOT", 0, 0);
        CHECK(NContentClass_MSG_NC_WRITE_FILE(fh), "Liedtext: Speichern fehlgeschlagen");
        FileClose(fh, 0);
        fh = FileCreate("ENTCHEN.MID", 0, 0);
        CHECK(NContentClass_MSG_NC_WRITE_MIDI(fh), "Liedtext: MIDI fehlgeschlagen");
        FileClose(fh, 0);
        NContentClass_MSG_NC_NEW();
        CHECK(g_lyricsLength[0] == 0 && !g_scoreText.rights[0], "Neu: Liedtext/Kopf nicht geleert");
        fh = FileOpen("ENTCHENT.NOT", 0);
        CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK, "Liedtext: Laden fehlgeschlagen");
        FileClose(fh, 0);
        LockAll();
        CHECK(g_lyricsLength[0] == strlen(t) && !memcmp(g_lockedLyrics[0], t, strlen(t)), "Liedtext: geladen anders");
        UnlockAll();
        CHECK(!strcmp(g_scoreText.lyricist, "Text: volkst\237mlich") && !strcmp(g_scoreText.subtitle, "Kinderlied"),
              "Kopfzeilen: geladen anders");
        /* alte Datei (NOTSATZ1) laesst sich noch lesen */
        fh = FileCreate("ALT.NOT", 0, 0);
        FileWrite(fh, NOT_MAGIC1, 8, FALSE);
        FileWrite(fh, &g_scoreHeader, sizeof g_scoreHeader, FALSE);
        { word n = g_staffEventCount[0]; FileWrite(fh, &n, 2, FALSE); FileWrite(fh, E(0, 0), n * sizeof(NEvent), FALSE); }
        FileClose(fh, 0);
        fh = FileOpen("ALT.NOT", 0);
        CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK && g_staffEventCount[0] == 27 && g_lyricsLength[0] == 0
              && !g_scoreText.subtitle[0], "Alte Datei (NOTSATZ1) nicht gelesen");
        FileClose(fh, 0);
    }

    /* ---------- 8. Choral mit Text, Haltebogen und Melisma ---------- */
    newScore(PR_CHOIR, -1, 3, 4, 0, "Lobe den Herren", "Melodie: Stralsund 1665");
    strcpy(g_scoreText.lyricist, "Text: Joachim Neander 1680");
    type("2f4f|2c4a|4g.8f4e|2d4c|2d4e|2f4g|4e.8d4e|2f.");
    ctl(VC_NEXT, 0);
    type("2c4c|2c4c|4ccc|4hcc|4cch|2c4c|4chc|2c.");
    ctl(VC_NEXT, 0);
    type("2a4a|2g4f|4efg|2f4e|2f4g|2a4c|4gfg|2a.");
    ctl(VC_NEXT, 0);
    type("2f4f|2e4f|4cdc|2d4a|2b4g|2f4e|4ccc|2f_.");
    {
        static const char s1[] =
            "Lo-be den Her-ren, den m\212ch-ti-gen K\232-nig der Eh-ren, _\r"
            "Lo-be den Her-ren, der al-les so herr-lich re-gie-ret,\r"
            "Lo-be den Her-ren, der k\237nst-lich und fein dich be-rei-tet,";
        static const char s4[] = "Lo-be den Her-ren, den m\212ch-ti-gen K\232-nig der Eh-ren";
        LyricsSet(0, s1, strlen(s1));
        LyricsSet(3, s4, strlen(s4));
        Changed(TRUE);
        LockAll();
        CHECK(g_verseCount[0] == 3 && g_verseCount[3] == 1 && g_verseCount[1] == 0, "Choral: Strophen %d %d %d",
              g_verseCount[0], g_verseCount[1], g_verseCount[3]);
        CHECK(g_layoutSystems[0].SY_staffY[1] - g_layoutSystems[0].SY_staffY[0] > g_staffLineSpacing * 4 + 3 * LyricsLineHeight(),
              "Choral: Alt-Zeile ueberdeckt den Text");
        UnlockAll();
        snap("09-choral-text", 0, 1.5, FALSE);
        snap("09b-choral-text-s2", 1, 1.5, FALSE);
    }

    /* ---------- 9. Text-Werkzeug: Silben tippen, Kopfzeilen, Schrift ---------- */
    newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
    type("4cdef2gg|4aaaa1g|4aaaa1g|4ffff2ee|4dddd1c");
    {
        MouseReturnParams r;
        sword y0, x, y, yT, yS, yN, yM;
        LockAll();
        y0 = g_layoutSystems[0].SY_top;
        UnlockAll();
        NProcessClass_MSG_NC_SET_MOUSE(MM_TEXT);
        LockAll();
        CHECK(g_layoutSystems[0].SY_top > y0, "Text-Werkzeug: kein Platz fuer die Kopfzeilen (Platzhalter)");
        /* unter die erste Note klicken */
        x = DOC_M + ColumnX(0, ONSET(0, 0)) / UNITS_PER_POINT;
        y = PageTop(0) + (g_layoutSystems[0].SY_lyricsY[0] + LyricsLineHeight() / 2) / UNITS_PER_POINT;
        UnlockAll();
        NScoreClass_MSG_META_START_SELECT(x, y, 0, &r);
        CHECK(g_textEditingActive && g_activeTextElement == TE_LYRICS && g_lyricPart == 0 && g_lyricVerse == 0 && g_lyricSyllableIndex == 0,
              "Text-Werkzeug: Klick unter die Note setzt keine Schreibmarke (%d %d %d)", g_textEditingActive, g_lyricVerse, g_lyricSyllableIndex);
        keys("Al-le mei-ne Ent-chen schwim-mxn");
        ctl(VC_BACKSPACE, 0); ctl(VC_BACKSPACE, 0);
        keys("en");
        LockAll();
        CHECK(g_lyricsLength[0] && !strcmp(g_lockedLyrics[0], "Al-le mei-ne Ent-chen schwim-men"),
              "Text-Werkzeug: Strophe 1 = \"%s\"", g_lockedLyrics[0] ? g_lockedLyrics[0] : "");
        UnlockAll();
        CHECK(g_lyricSyllableIndex == 7, "Text-Werkzeug: Schreibmarke an Silbe %d statt 8", g_lyricSyllableIndex + 1);
        ctl(VC_DOWN, 0); ctl(VC_HOME, 0);
        keys("Al-le mei-ne _ chen");
        LockAll();
        CHECK(!strcmp(g_lockedLyrics[0], "Al-le mei-ne Ent-chen schwim-men\rAl-le mei-ne _ chen"),
              "Text-Werkzeug: Strophe 2 = \"%s\"", g_lockedLyrics[0]);
        CHECK(g_verseCount[0] == 2, "Text-Werkzeug: %d Strophen", g_verseCount[0]);
        UnlockAll();
        /* Entf nimmt Silbe 5 heraus, Einfg setzt eine leere davor */
        ctl(VC_LEFT, 0);                        /* auf "_" (Silbe 5) */
        ctl(VC_DEL, 0);
        LockAll();
        CHECK(!strcmp(g_lockedLyrics[0], "Al-le mei-ne Ent-chen schwim-men\rAl-le mei-ne chen"),
              "Entf: \"%s\"", g_lockedLyrics[0]);
        UnlockAll();
        ctl(VC_INS, 0);
        LockAll();
        CHECK(!strcmp(g_lockedLyrics[0], "Al-le mei-ne Ent-chen schwim-men\rAl-le mei-ne _ chen"),
              "Einfg: \"%s\"", g_lockedLyrics[0]);
        UnlockAll();
        snap("10-textwerkzeug", 0, 1.5, TRUE);
        /* Rueckgaengig: Strophe 2 (seit dem Wechsel der Strophe) weg */
        NProcessClass_MSG_NC_UNDO();
        LockAll();
        CHECK(!strcmp(g_lockedLyrics[0], "Al-le mei-ne Ent-chen schwim-men"), "Rueckgaengig Text: \"%s\"", g_lockedLyrics[0]);
        UnlockAll();
        NProcessClass_MSG_NC_REDO();            /* und wieder her */
        LockAll();
        CHECK(VerseCount(0) == 2, "Wiederherstellen Text");
        UnlockAll();
        ctl(VC_ESCAPE, 0);
        CHECK(!g_textEditingActive, "Esc beendet die Texteingabe nicht");

        /* Kopfzeilen: auf den Platzhalter "Titel" klicken */
        TitleRows(&yT, &yS, &yN, &yM);
        NScoreClass_MSG_META_START_SELECT(DOC_M + PG_W / 2 / UNITS_PER_POINT,
                                          PageTop(0) + (yT - 5 * UNITS_PER_POINT) / UNITS_PER_POINT, 0, &r);
        CHECK(g_textEditingActive && g_activeTextElement == TE_TITLE, "Klick auf den Titel (%d %d)", g_textEditingActive, g_activeTextElement);
        keys("Alle meine Entchen");
        ctl(VC_TAB, 0);
        keys("Kinderlied");
        ctl(VC_DOWN, 0);
        keys("Text: volkst\237mlich");
        ctl(VC_HOME, 0); ctl(VC_DEL, 0); keys("T");
        ctl(VC_ESCAPE, 0);
        CHECK(!strcmp(g_scoreHeader.SH_title, "Alle meine Entchen") && !strcmp(g_scoreText.subtitle, "Kinderlied")
              && !strcmp(g_scoreText.lyricist, "Text: volkst\237mlich"),
              "Kopfzeilen: \"%s\" \"%s\" \"%s\"", g_scoreHeader.SH_title, g_scoreText.subtitle, g_scoreText.lyricist);
        TitleRows(&yT, &yS, &yN, &yM);
        NScoreClass_MSG_META_START_SELECT(DOC_M + (PG_W - MG_R) / UNITS_PER_POINT - 10,
                                          PageTop(0) + (yN - 4 * UNITS_PER_POINT) / UNITS_PER_POINT, 0, &r);
        CHECK(g_textEditingActive && g_activeTextElement == TE_COMPOSER, "Klick rechts: Komponist (%d)", g_activeTextElement);
        keys("Melodie: Volkslied");
        /* Schrift-Menues fuer den Komponisten: 14 Punkt, kursiv */
        NProcessClass_MSG_VIS_TEXT_SET_POINT_SIZE(WW(14), 0, 0);
        NProcessClass_MSG_VIS_TEXT_SET_TEXT_STYLE(0, 0, 0xff, TS_ITALIC, 0, 0);
        CHECK(g_scoreText.fmt[TE_COMPOSER].size == 14 && g_scoreText.fmt[TE_COMPOSER].style == TS_ITALIC
              && g_scoreText.fmt[TE_COMPOSER].fid == FID_DTC_URW_ROMAN, "Schrift Komponist");
        /* Titel: Groesse 24 - fett bleibt */
        TextSetElement(TE_TITLE);
        NProcessClass_MSG_VIS_TEXT_SET_POINT_SIZE(WW(24), 0, 0);
        CHECK(g_scoreText.fmt[TE_TITLE].style == TS_BOLD && TextElementPointSize(TE_TITLE) == 24, "Titel 24 fett");
        CHECK(mockNP.NPSC_pointSize == MakeWWFixed(24) && mockNS.NTSC_styles == TS_BOLD,
              "Meldung an Groesse/Stil-Steuerung (%ld)", (long) (mockNP.NPSC_pointSize >> 16));
        /* Stil-Steuerung: kursiv dazu, dann fett weg */
        NProcessClass_MSG_VIS_TEXT_SET_TEXT_STYLE(0, 0, 0, TS_ITALIC, 0, 0);
        NProcessClass_MSG_VIS_TEXT_SET_TEXT_STYLE(0, 0, TS_BOLD, 0, 0, 0);
        CHECK(g_scoreText.fmt[TE_TITLE].style == TS_ITALIC, "Stil-Bits setzen/loeschen (%d)", g_scoreText.fmt[TE_TITLE].style);
        NProcessClass_MSG_VIS_TEXT_SET_TEXT_STYLE(0, 0, TS_ITALIC, TS_BOLD, 0, 0);
        /* Liedtext in URW Sans (Eintrag 2 der Liste) */
        TextSetElement(TE_LYRICS);
        NProcessClass_MSG_VIS_TEXT_SET_FONT_ID(FID_DTC_URW_SANS, 0, 0);
        CHECK(g_scoreText.fmt[TE_LYRICS].fid == FID_DTC_URW_SANS && mockNF.NFC_fontID == FID_DTC_URW_SANS,
              "Liedtext URW Sans");
        ctl(VC_ESCAPE, 0);
        /* Rechte unten anklicken */
        NScoreClass_MSG_META_START_SELECT(DOC_M + PG_W / 2 / UNITS_PER_POINT,
                                          PageTop(0) + (RIGHTS_Y - 3 * UNITS_PER_POINT) / UNITS_PER_POINT, 0, &r);
        CHECK(g_textEditingActive && g_activeTextElement == TE_RIGHTS, "Klick auf die Rechte (%d)", g_activeTextElement);
        keys("gemeinfrei");
        snap("11-kopfzeilen", 0, 1.5, TRUE);
        NProcessClass_MSG_NC_SET_MOUSE(MM_POINTER);
        CHECK(!g_textEditingActive, "Zeiger: Schreibmarke bleibt");
        snap("12-text-druck", 0, 1.5, FALSE);
        /* speichern und laden: Schriften bleiben */
        fh = FileCreate("TEXT.NOT", 0, 0);
        CHECK(NContentClass_MSG_NC_WRITE_FILE(fh), "Text: Speichern");
        FileClose(fh, 0);
        NContentClass_MSG_NC_NEW();
        fh = FileOpen("TEXT.NOT", 0);
        CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK && g_scoreText.fmt[TE_COMPOSER].size == 14
              && g_scoreText.fmt[TE_LYRICS].fid == FID_DTC_URW_SANS && !strcmp(g_scoreText.rights, "gemeinfrei"),
              "Text: Schriften nach dem Laden anders");
        FileClose(fh, 0);
    }

    /* ---------- 10. Rueckgaengig in vielen Schritten, Wiederholen ---------- */
    newScore(PR_TREBLE, 0, 4, 4, 0, "Undo", "");
    UndoClear();
    type("4cdefgahc");
    CHECK(g_staffEventCount[0] == 8 && g_undoCount == 8, "Undo: %d Noten, %d Schritte", g_staffEventCount[0], g_undoCount);
    for (e = 0; e < 5; e++) NProcessClass_MSG_NC_UNDO();
    CHECK(g_staffEventCount[0] == 3 && g_undoCount == 3 && g_redoCount == 5, "Undo 5x: %d Noten (%d/%d)", g_staffEventCount[0], g_undoCount, g_redoCount);
    NProcessClass_MSG_NC_REDO();
    NProcessClass_MSG_NC_REDO();
    CHECK(g_staffEventCount[0] == 5 && E(0, 4)->NE_step[0] == 4 && g_curPos == 5, "Redo 2x: %d Noten, Cursor %d", g_staffEventCount[0], g_curPos);
    type("4e");                             /* neue Aenderung: Wiederholen verfaellt */
    CHECK(g_redoCount == 0 && g_staffEventCount[0] == 6, "Nach Aenderung: Redo %d", g_redoCount);
    strcpy(g_scoreHeader.SH_title, "X");
    NProcessClass_MSG_NC_PROPS_APPLY();     /* Dialog-OK ist auch ein Schritt */
    for (e = 0; e < 60; e++) type("4c");
    CHECK(g_undoCount == UNDO_MAX, "Undo: %d Schritte statt hoechstens %d", g_undoCount, UNDO_MAX);
    for (e = 0; e < 70; e++) NProcessClass_MSG_NC_UNDO();
    CHECK(g_staffEventCount[0] == 66 - UNDO_MAX, "Undo bis zum Anfang: %d Noten", g_staffEventCount[0]);

    /* ---------- 11. GEOS-Dokument: speichern, schliessen, oeffnen, importieren ---------- */
    {
        word n0;
        char t0[64];
        g_curDoc = (optr) "D1";
        mockDirty = 0;
        newScore(PR_TREBLE, 0, 4, 4, 0, "Dokument", "Komponist");
        type("4cdefg");
        LyricsSet(0, "eins zwei drei", 14);
        strcpy(g_scoreText.rights, "Rechte");
        Changed(TRUE);
        CHECK(mockDirty == 1 && g_scoreDirty, "Dokument: als geaendert gemeldet %d", mockDirty);
        n0 = g_staffEventCount[0];
        strcpy(t0, g_scoreHeader.SH_title);
        NContentClass_MSG_GEN_DOCUMENT_WRITE_CACHED_DATA_TO_FILE(g_curDoc, 1);
        CHECK(mockVMMap && !g_scoreDirty, "Dokument: nicht gespeichert");
        oself = g_curDoc;
        NContentClass_MSG_GEN_DOCUMENT_DETACH_UI_FROM_DOCUMENT(g_curDoc, 1);
        CHECK(!g_curDoc, "Dokument schliessen");
        oself = (optr) "D1";
        NContentClass_MSG_GEN_DOCUMENT_ATTACH_UI_TO_DOCUMENT((optr) "D1", 1);
        LockAll();
        CHECK(g_curDoc && g_staffEventCount[0] == n0 && !strcmp(g_scoreHeader.SH_title, t0),
              "Dokument oeffnen: Partitur anders (%d Noten, Titel %s)",
              g_staffEventCount[0], g_scoreHeader.SH_title);
        UnlockAll();
        /* neues Dokument */
        CHECK(!NContentClass_MSG_GEN_DOCUMENT_INITIALIZE_DOCUMENT_FILE((optr) "D2", 2),
              "Neues Dokument: Initialize");
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        CHECK(g_staffEventCount[0] == 0, "Neues Dokument nicht leer");
        /* *.NOT importieren, Rueckgaengig */
        fh = FileOpen("ENTCHENT.NOT", 0);
        CHECK(NContentClass_MSG_NC_IMPORT_FILE(fh) == FERR_OK && g_staffEventCount[0] == 27 && g_scoreDirty,
              "Import: %d Noten", g_staffEventCount[0]);
        FileClose(fh, 0);
        NProcessClass_MSG_NC_UNDO();
        CHECK(g_staffEventCount[0] == 0, "Import rueckgaengig");
        fh = FileOpen("ENTCHEN.MID", 0);
        CHECK(NContentClass_MSG_NC_IMPORT_FILE(fh) == FERR_FORMAT && g_staffEventCount[0] == 0,
              "Import einer falschen Datei");
        FileClose(fh, 0);
        g_curDoc = 0;
    }

    /* ---------- 12. Grafik 2.0: Konverter-Eingabe, Auftakt, Zoom ---------- */
    {
        static GObj objs[7];
        static byte dat[64];
        int t;
        newScore(PR_TREBLE, 0, 4, 4, 1, "Grafik", "");
        type("4cdef");
        /* Alle 7 Alt-Objektarten an den Konverter (Stub zaehlt) */
        memset(objs, 0, sizeof(objs));
        for (t = 0; t < 7; t++) {
            objs[t].type = (byte)(GO_LINE + t);
            objs[t].x1 = 10; objs[t].y1 = 10;
            objs[t].x2 = 100; objs[t].y2 = 80;
            objs[t].flags = (t & 1) ? GF_BACK : 0;
        }
        mockGfxConverted = 0;
        memset(mockGfxTypes, 0, sizeof(mockGfxTypes));
        CHECK(GfxConvertOld(objs, 7, dat, sizeof(dat)) &&
              mockGfxConverted == 7, "Konverter: 7 Alt-Arten (%d)",
              mockGfxConverted);
        for (t = 0; t < 7; t++)
            CHECK(mockGfxTypes[GO_LINE + t] == 1,
                  "Konverter: Art %d fehlt", GO_LINE + t);
        /* Auftakt: pickup zaehlt Achtel (Maria: 1 = 24 Ticks) */
        g_scoreHeader.SH_pickup = 1;
        CHECK(PickupTicks() == 24, "Auftakt 1 Achtel = 24 Ticks (%d)",
              PickupTicks());
        g_scoreHeader.SH_pickup = 2;
        CHECK(PickupTicks() == 48, "Auftakt 2 Achtel = 48 Ticks (%d)",
              PickupTicks());
        g_scoreHeader.SH_pickup = 0;
        /* Zoom: Handler setzt g_settingZoom (Ansicht folgt in GEOS) */
        NProcessClass_MSG_NC_SET_ZOOM(50, 0, 0);
        CHECK(g_settingZoom == 50, "Zoom 50 (%d)", g_settingZoom);
        NProcessClass_MSG_NC_SET_ZOOM(100, 0, 0);
        CHECK(g_settingZoom == 100, "Zoom 100 (%d)", g_settingZoom);
        snap("13-grafik", 0, 1.5, TRUE);
    }

    /* ---- 15: Seitenformate und kleine Notengroessen ---- */
    printf("15: Formate und Notengroessen\n");
    {
        static const word pw[NUM_PAGE_FORMATS] = { 595, 842, 842, 1191 };
        static const word ph[NUM_PAGE_FORMATS] = { 842, 595, 1191, 842 };
        static const char *fn[NUM_PAGE_FORMATS] = { "16-a4-hoch", "17-a4-quer",
                                       "18-a3-hoch", "19-a3-quer" };
        word f, sz;
        newScore(PR_PIANO, 1, 3, 4, 0, "Format-Test", "Notensatz");
        type("4d^8g_ahc|4dg_g|4e^8cdef|4gg_g|4c8dcha|4h8chag|4f8gahg|2a.");
        ctl(VC_NEXT, 0);
        type("2g^4a|2h.|2c.|2h.|2a.|2g.|4d^hg|2d^.");
        for (f = 0; f < NUM_PAGE_FORMATS; f++) {
            for (sz = 4; sz <= 5; sz++) {       /* mikro und tiny */
                word i;
                g_scoreHeader.SH_pageFormat = (byte) f;
                g_scoreHeader.SH_staffSize = (byte) sz;
                Changed(TRUE);
                CHECK(PageWidthPt() == pw[f] && PageHeightPt() == ph[f],
                      "Format %d: %d x %d statt %d x %d", f, PageWidthPt(), PageHeightPt(), pw[f], ph[f]);
                CHECK(g_staffLineSpacing == sz * UNITS_PER_POINT, "Groesse %d: Linienabstand %d", sz, g_staffLineSpacing);
                CHECK(DocumentWidth() == DOC_M * 2 + pw[f], "Format %d: DocumentWidth %d", f, DocumentWidth());
                CHECK(g_pageCount >= 1 && g_layoutSystemCount >= 1, "Format %d Groesse %d: kein Satz", f, sz);
                LockAll();
                for (i = 0; i < g_layoutSystemCount; i++) {
                    CHECK(g_layoutSystems[i].SY_bottom <= PG_H - MG_B + g_staffLineSpacing,
                          "Format %d Groesse %d: System %d ragt unten heraus (%d > %d)",
                          f, sz, i, g_layoutSystems[i].SY_bottom, PG_H - MG_B);
                    CHECK(g_layoutColumns[g_layoutSystems[i].SY_lastColumn].CO_x <= PG_W - MG_R + g_staffLineSpacing,
                          "Format %d Groesse %d: System %d ragt rechts heraus", f, sz, i);
                }
                UnlockAll();
            }
            g_scoreHeader.SH_staffSize = 4;                       /* Bild in mikro */
            Changed(TRUE);
            snap(fn[f], 0, 1.0, TRUE);
        }
        /* Maus trifft auch bei mikro (Trefferflaeche wie bei klein) */
        g_scoreHeader.SH_pageFormat = PF_A4L;
        g_scoreHeader.SH_staffSize = 4;
        Changed(TRUE);
        {
            MouseReturnParams r;
            sword x, y;
            LockAll();
            x = DOC_M + ColumnX(0, ONSET(0, 0)) / UNITS_PER_POINT + 5;    /* 5 Punkt daneben */
            y = PageTop(0) + (g_layoutSystems[0].SY_staffY[0] + g_staffLineSpacing * 2) / UNITS_PER_POINT;
            UnlockAll();
            g_selectedEvent = 0xffff;
            NScoreClass_MSG_META_START_SELECT(x, y, 0, &r);
            CHECK(g_selectedEvent == 0, "mikro: Note mit der Maus nicht getroffen (sel %d)", g_selectedEvent);
        }
        /* Speichern und Laden erhaelt Format und Groesse */
        g_scoreHeader.SH_pageFormat = PF_A3L;
        g_scoreHeader.SH_staffSize = 4;
        Changed(TRUE);
        fh = FileCreate("FORMAT.NOT", 0, 0);
        CHECK(NContentClass_MSG_NC_WRITE_FILE(fh), "Format: Speichern");
        FileClose(fh, 0);
        NContentClass_MSG_NC_NEW();
        CHECK(g_scoreHeader.SH_pageFormat == PF_A4P && g_scoreHeader.SH_staffSize == 7, "Neu: nicht A4 hoch/mittel");
        fh = FileOpen("FORMAT.NOT", 0);
        CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK &&
              g_scoreHeader.SH_pageFormat == PF_A3L && g_scoreHeader.SH_staffSize == 4 && PageWidthPt() == 1191,
              "Format nach dem Laden: %d, Groesse %d", g_scoreHeader.SH_pageFormat, g_scoreHeader.SH_staffSize);
        FileClose(fh, 0);
        /* Altes Beispieldokument (ohne Formatangabe) = A4 hochkant */
        {
            FILE *bf = fopen("../beispiele/MENUETT.NOT", "rb");
            unsigned char buf[8192];
            long n = bf ? (long) fread(buf, 1, sizeof buf, bf) : 0;
            if (bf) fclose(bf);
            CHECK(n > 200, "Beispiel MENUETT.NOT nicht lesbar (%ld Byte)", n);
            fh = FileCreate("ALTBEISPIEL.NOT", 0, 0);
            FileWrite(fh, buf, (word) n, FALSE);
            FileClose(fh, 0);
            fh = FileOpen("ALTBEISPIEL.NOT", 0);
            CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK &&
                  g_scoreHeader.SH_pageFormat == PF_A4P && PageWidthPt() == 595 && PageHeightPt() == 842,
                  "Altes Beispiel: Format %d statt A4 hoch", g_scoreHeader.SH_pageFormat);
            FileClose(fh, 0);
            /* Unsinniges Format / zu kleine Groesse in der Datei:
             * Kopf steht ab Byte 8, size bei +113, pageFmt bei +118 */
            buf[8 + 118] = 9;
            buf[8 + 113] = 3;
            fh = FileCreate("KAPUTT.NOT", 0, 0);
            FileWrite(fh, buf, (word) n, FALSE);
            FileClose(fh, 0);
            fh = FileOpen("KAPUTT.NOT", 0);
            CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK &&
                  g_scoreHeader.SH_pageFormat == PF_A4P && g_scoreHeader.SH_staffSize == 7,
                  "Kaputter Kopf: Format %d, Groesse %d", g_scoreHeader.SH_pageFormat, g_scoreHeader.SH_staffSize);
            FileClose(fh, 0);
        }
        /* Seiten je Spalte wegen der 16-Bit-Koordinaten:
         * A3 hoch 27, A4 hoch 38; mehr Seiten stehen in
         * weiteren Spalten daneben (Abschnitt 23). */
        g_scoreHeader.SH_pageFormat = PF_A3P;
        CHECK(MaxRows() == 27, "A3 hoch: MaxRows %d statt 27", MaxRows());
        g_scoreHeader.SH_pageFormat = PF_A4P;
        CHECK(MaxRows() == 38, "A4 hoch: MaxRows %d statt 38", MaxRows());
    }

    /* ---- 16: Abspielen ohne Flackern (nur Ausschnitt neu) ---- */
    printf("16: Abspielen, Zeichenbereich\n");
    {
        long fullArea, clipArea;
        int fullCnt, clipCnt;
        newScore(PR_CHOIR, 2, 4, 4, 1, "Flacker-Test", "Notensatz");
        type("8d4fga|4h2a|8gahc^4d2c");
        ctl(VC_NEXT, 0); type("8f4dfd|4d2f|8efgd4f2e");
        ctl(VC_NEXT, 0); type("8d4dfd|4g2f|8cgah4d2a_");
        ctl(VC_NEXT, 0); type("8d4ddd|4g2d|8ccdd4d2d_");
        g_scoreHeader.SH_staffSize = 6;
        Changed(TRUE);
        /* ganze Seite zeichnen (Maske riesig) */
        mockFillArea = 0; mockDrawCnt = 0;
        NScoreClass_MSG_VIS_DRAW(1);
        fullArea = mockFillArea; fullCnt = mockDrawCnt;
        /* Ausschnitt wie beim Notenwechsel: 60 x 90 Punkt um eine Note */
        LockAll();
        mockMaskL = DOC_M + ColumnX(0, ONSET(0, 2)) / UNITS_PER_POINT - 30;
        mockMaskT = PageTop(0) + g_layoutSystems[0].SY_staffY[0] / UNITS_PER_POINT - 30;
        UnlockAll();
        mockMaskR = mockMaskL + 60;
        mockMaskB = mockMaskT + 90;
        mockFillArea = 0; mockDrawCnt = 0;
        NScoreClass_MSG_VIS_DRAW(1);
        clipArea = mockFillArea; clipCnt = mockDrawCnt;
        mockMaskL = mockMaskT = -30000; mockMaskR = mockMaskB = 30000;
        printf("   ganze Seite: %ld Fuellflaeche, %d Befehle; "
               "Ausschnitt: %ld, %d Befehle\n",
               fullArea, fullCnt, clipArea, clipCnt);
        CHECK(clipArea * 20 < fullArea,
              "Ausschnitt loescht zu viel (%ld von %ld)", clipArea, fullArea);
        CHECK(clipCnt < fullCnt,
              "Ausschnitt zeichnet zu viel (%d von %d Befehlen)", clipCnt, fullCnt);
    }

    /* ---- 17: Kopf immer da, Uebermalen ohne Weiss-Loeschen ---- */
    printf("17: Kopf und flackerfreies Uebermalen\n");
    {
        /* Maske beginnt erst am ersten System (so fehlten in 1.2
         * Ueberschrift und Texte): Der Kopf muss trotzdem gezeichnet
         * werden, die Maske schneidet ihn am Bildschirm zurecht. */
        char buf[65536];
        long n;
        FILE *f;
        LockAll();
        mockMaskL = 0;
        mockMaskT = PageTop(0) + g_layoutSystems[0].SY_top / UNITS_PER_POINT;
        UnlockAll();
        mockMaskR = DocumentWidth();
        mockMaskB = mockMaskT + 300;
        fclose(LOG);
        LOG = fopen("out/17-kopf.log", "w");
        /* Kopfzeile fuer render.py, wie in den anderen Protokollen */
        fprintf(LOG, "SIZE %d %d\n", DocumentWidth(), DocumentHeight() > 1300 ? 1300 : DocumentHeight());
        NScoreClass_MSG_VIS_DRAW(1);
        fclose(LOG);
        LOG = fopen("/dev/null", "w");
        f = fopen("out/17-kopf.log", "r");
        n = f ? (long) fread(buf, 1, sizeof(buf) - 1, f) : 0;
        if (f) fclose(f);
        buf[n] = 0;
        CHECK(strstr(buf, "Flacker-Test") != NULL,
              "Kopf (Titel) fehlt bei Maske ab erstem System");
        mockMaskL = mockMaskT = -30000; mockMaskR = mockMaskB = 30000;

        /* Notenwechsel: direkt uebermalen loescht nichts weiss,
         * der alte Weg (ungueltig + MSG_VIS_DRAW) fuellte den
         * Ausschnitt weiss - das war das Restflackern. */
        LockAll();
        mockMaskL = DOC_M + ColumnX(0, ONSET(0, 2)) / UNITS_PER_POINT - 30;
        mockMaskT = PageTop(0) + g_layoutSystems[0].SY_staffY[0] / UNITS_PER_POINT - 30;
        UnlockAll();
        mockMaskR = mockMaskL + 60;
        mockMaskB = mockMaskT + 90;
        mockWhiteArea = 0;
        NScoreClass_MSG_VIS_DRAW(1);
        printf("   alter Weg: %ld weiss geloescht; ", mockWhiteArea);
        CHECK(mockWhiteArea > 0, "Vergleichswert fehlt (kein Weiss)");
        mockMaskL = mockMaskT = -30000; mockMaskR = mockMaskB = 30000;
        mockWhiteArea = 0; mockDrawCnt = 0;
        LockAll();
        drawEv(0, 2);
        UnlockAll();
        printf("Uebermalen: %ld weiss, %d Befehle\n",
               mockWhiteArea, mockDrawCnt);
        CHECK(mockWhiteArea == 0,
              "Uebermalen loescht %ld weiss (Flackern)", mockWhiteArea);
        CHECK(mockDrawCnt > 0, "Uebermalen zeichnet nichts");

        /* Abspiel-Reparatur (21.12.2026): Ein Notenwechsel
         * malt zweimal den Ausschnitt (alte Note schwarz,
         * neue gruen). Dabei darf keine grobj-Ebene gezeichnet
         * werden, wenn sie leer ist oder ihr Objekt den
         * Ausschnitt nicht beruehrt, und Ink darf die
         * Zeichenwerte nur einmal je Uebermalen zuruecksetzen
         * (vorher: vier Ebenen-Zeichnungen und acht Werte bei
         * jedem Farbwechsel - Stocken bei Johannes). Der Stub
         * in mkharness.py prueft wie ngrobj.goc. */
        mockGfxChild[0] = mockGfxChild[1] = 0;
        mockGfxDrawCalls = mockGfxDrawn = mockInkResets = 0;
        LockAll();
        drawEv(0, 2);      /* alte Note schwarz */
        drawEv(0, 3);      /* neue Note gruen */
        UnlockAll();
        printf("   Notenwechsel ohne Grafik: %d Ebenen gefragt, "
               "%d gezeichnet, %d Ink-Zuruecksetzen, "
               "Ausschnitt %dx%d Punkte\n",
               mockGfxDrawCalls, mockGfxDrawn, mockInkResets,
               mockGfxClip[2] - mockGfxClip[0],
               mockGfxClip[3] - mockGfxClip[1]);
        CHECK(mockGfxDrawCalls == 4,
              "Ebenen-Abfragen je Notenwechsel: %d statt 4",
              mockGfxDrawCalls);
        CHECK(mockGfxDrawn == 0,
              "leere Ebenen gezeichnet: %d", mockGfxDrawn);
        CHECK(mockInkResets == 2,
              "Ink-Zuruecksetzen je Notenwechsel: %d statt 2",
              mockInkResets);
        CHECK(mockGfxClip[2] - mockGfxClip[0] < 200 &&
              mockGfxClip[3] - mockGfxClip[1] < 200,
              "Ausschnitt zu gross: %dx%d",
              mockGfxClip[2] - mockGfxClip[0],
              mockGfxClip[3] - mockGfxClip[1]);
        /* Objekt hinter den Noten, aber weit weg vom
         * Ausschnitt: Ebene wird nicht gezeichnet. */
        mockGfxChild[0] = 1;
        mockGfxObj[0].RD_left = 0; mockGfxObj[0].RD_top = 0;
        mockGfxObj[0].RD_right = 10; mockGfxObj[0].RD_bottom = 10;
        mockGfxDrawCalls = mockGfxDrawn = mockInkResets = 0;
        drawEv(0, 2);
        CHECK(mockGfxDrawn == 0,
              "Objekt ausserhalb gezeichnet: %d", mockGfxDrawn);
        /* Objekt hinter den Noten im Ausschnitt: genau diese
         * Ebene einmal zeichnen, Ink trotzdem nur einmal. */
        mockGfxObj[0].RD_left = -1000; mockGfxObj[0].RD_top = -1000;
        mockGfxObj[0].RD_right = 30000;
        mockGfxObj[0].RD_bottom = 30000;
        mockGfxDrawCalls = mockGfxDrawn = mockInkResets = 0;
        drawEv(0, 2);
        printf("   Objekt hinter Noten im Ausschnitt: %d von %d "
               "Ebenen gezeichnet, %d Ink-Zuruecksetzen\n",
               mockGfxDrawn, mockGfxDrawCalls, mockInkResets);
        CHECK(mockGfxDrawn == 1,
              "Ebene hinter Noten: %d statt 1 gezeichnet",
              mockGfxDrawn);
        CHECK(mockInkResets == 1,
              "Ink-Zuruecksetzen mit Ebene hinten: %d statt 1",
              mockInkResets);
        /* Objekt vor den Noten im Ausschnitt: Ebene einmal,
         * danach setzt Ink fuer Cursor/Seitenzahl noch einmal
         * zurueck (Bibliothek war am GState) - mehr nicht. */
        mockGfxChild[0] = 0; mockGfxChild[1] = 1;
        mockGfxObj[1] = mockGfxObj[0];
        mockGfxDrawCalls = mockGfxDrawn = mockInkResets = 0;
        drawEv(0, 2);
        printf("   Objekt vor Noten im Ausschnitt: %d von %d "
               "Ebenen gezeichnet, %d Ink-Zuruecksetzen\n",
               mockGfxDrawn, mockGfxDrawCalls, mockInkResets);
        CHECK(mockGfxDrawn == 1,
              "Ebene vor Noten: %d statt 1 gezeichnet",
              mockGfxDrawn);
        CHECK(mockInkResets <= 2,
              "Ink-Zuruecksetzen mit Ebene vorn: %d",
              mockInkResets);
        mockGfxChild[0] = mockGfxChild[1] = 0;
    }

        /* ---- 18: MIDI-Import ---- */
        printf("18: MIDI-Import\n");
        {
            static char a[40000], b[40000];
            static const char *rt[] = { "ENTCHENT.NOT", "MENUETT.NOT" };
            word i, err;
            char *l;

            /* hin und zurueck: Notensatz -> MIDI -> Notensatz */
            for (i = 0; i < 2; i++) {
                NContentClass_MSG_NC_NEW();
                fh = FileOpen(rt[i], 0);
                CHECK(fh && NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK, "%s laden", rt[i]);
                FileClose(fh, 0);
                if (i == 1) {                   /* Werte aus 1.1: kleine Noten, anderes Format */
                    g_scoreHeader.SH_staffSize = 4;
                    g_scoreHeader.SH_pageFormat = (NUM_PAGE_FORMATS > 1) ? 1 : 0;
                    Changed(TRUE);
                }
                DumpScore(a, sizeof(a));
                fh = FileCreate("RT.MID", 0, 0);
                CHECK(NContentClass_MSG_NC_WRITE_MIDI(fh), "RT.MID schreiben");
                FileClose(fh, 0);
                NContentClass_MSG_NC_NEW();
                err = ImportMid("RT.MID");
                DumpScore(b, sizeof(b));
                CHECK(err == FERR_OK && !strcmp(a, b), "Hin und zurueck %s (err %d):\n  vorher  %s\n  nachher %s",
                      rt[i], err, a, b);
            }

            /* A: Melodie, F-Dur, 3/4, Auftakt, Liedtext, ungenaue Zeiten */
            NContentClass_MSG_NC_NEW();
            err = ImportMid("MI_A.MID");
            DumpScore(a, sizeof(a));
            printf("  A: %s\n", a);
            CHECK(err == FERR_OK && g_scoreHeader.SH_key == -1 && g_scoreHeader.SH_meterNum == 3 && g_scoreHeader.SH_meterDen == 4 &&
                  g_scoreHeader.SH_tempo == 120 && g_scoreHeader.SH_pickup == 2 && g_scoreHeader.SH_staffCount == 1 &&
                  !strcmp(g_scoreHeader.SH_title, "Testlied A") && !strcmp(g_scoreText.rights, "(c) 2026 Test"),
                  "A: Kopf");
            CHECK(strstr(a, "S0 c0: 2,0+0 2,3+0 2,4+0 2,5+0 1,6-1 2,5+0 2,4+0 3,3+0 3,4+0 2,5+0 1.,3+0 ") != NULL,
                  "A: Noten");
            l = (char *) MemLock(g_lyricsHandle[0]);
            CHECK(g_lyricsLength[0] && !strncmp(l, "Al-le mei-ne Ent-chen schwim-men auf dem See", g_lyricsLength[0]),
                  "A: Liedtext \"%.*s\"", g_lyricsLength[0], l);
            MemUnlock(g_lyricsHandle[0]);
            snap("18-midi-a", 0, 1.0, FALSE);

            /* B: eine Klavierspur -> rechte und linke Hand */
            NContentClass_MSG_NC_NEW();
            err = ImportMid("MI_B.MID");
            DumpScore(a, sizeof(a));
            printf("  B: %s\n", a);
            CHECK(err == FERR_OK && g_scoreHeader.SH_staffCount == 2 && g_scoreHeader.SH_preset == PR_PIANO &&
                  g_scoreHeader.SH_clef[0] == CLEF_G && g_scoreHeader.SH_clef[1] == CLEF_F && g_scoreHeader.SH_tempo == 100 &&
                  g_staffEventCount[0] == 16 && g_staffEventCount[1] == 8, "B: Klavier geteilt");
            CHECK(strstr(a, "S1 c1: 1,-7+0,-3+0 1,-10+0 ") != NULL, "B: linke Hand Akkord");

            /* C: sechs Stimmen und Schlagzeug -> die 4 groessten */
            NContentClass_MSG_NC_NEW();
            err = ImportMid("MI_C.MID");
            DumpScore(a, sizeof(a));
            CHECK((err & 0xff) == FERR_OK && (err & MIW_PARTS) && g_scoreHeader.SH_staffCount == 4 &&
                  g_staffEventCount[0] >= 8 && strstr(a, ",0+0") && !strstr(a, ",-17"), "C: 4 Stimmen (err %x) %s", err, a);

            /* D: Karaoke */
            NContentClass_MSG_NC_NEW();
            err = ImportMid("MI_D.MID");
            l = (char *) MemLock(g_lyricsHandle[0]);
            CHECK(err == FERR_OK && g_lyricsLength[0] && !strncmp(l, "Kuk-kuck, kuk-kuck ruft's aus", g_lyricsLength[0]),
                  "D: Karaoke-Text \"%.*s\"", g_lyricsLength[0], l);
            MemUnlock(g_lyricsHandle[0]);

            /* F: lang, Triolen, Legato, Pedal: darf nicht abstuerzen */
            NContentClass_MSG_NC_NEW();
            err = ImportMid("MI_F.MID");
            CHECK((err & 0xff) == FERR_OK && (err & MIW_LONG) && g_staffEventCount[0] <= MAX_STAFF_EVENTS && g_staffEventCount[0] > 1000 &&
                  g_scoreHeader.SH_meterNum == 6 && g_scoreHeader.SH_meterDen == 8, "F: lange Datei (err %x, %d/%d Ereignisse)", err, g_staffEventCount[0],
                  g_scoreHeader.SH_staffCount > 1 ? g_staffEventCount[1] : 0);
            printf("  F: %d Notenzeilen, %d und %d Ereignisse, Auftakt %d\n", g_scoreHeader.SH_staffCount, g_staffEventCount[0],
                   g_scoreHeader.SH_staffCount > 1 ? g_staffEventCount[1] : 0, g_scoreHeader.SH_pickup);
            snap("18-midi-import", 0, 1.0, FALSE);

            /* G: Menuett aus einer MIDI-Datei ohne Notensatz-Block (fremd):
             * Noten und Schluessel wie in der Partitur */
            NContentClass_MSG_NC_NEW();
            fh = FileOpen("MENUETT.NOT", 0);
            NContentClass_MSG_NC_READ_FILE(fh);
            FileClose(fh, 0);
            DumpScore(a, sizeof(a));
            NContentClass_MSG_NC_NEW();
            err = ImportMid("MENUALT.MID");
            DumpScore(b, sizeof(b));
            CHECK(err == FERR_OK && !strcmp(strchr(a, '\n'), strchr(b, '\n')),
                  "G: Menuett fremd:\n  Partitur %s\n  Import   %s", a, b);

            /* E: kaputt -> Fehler, alte Partitur bleibt */
            DumpScore(a, sizeof(a));
            err = ImportMid("MI_E.MID");
            DumpScore(b, sizeof(b));
            CHECK(err == FERR_FORMAT && !strcmp(a, b), "E: kaputte Datei (err %d)", err);
            /* Speichern nach Import (KR-09 bei Johannes in 1.5):
             * Import muss geaendert melden, DocPack muss einen
             * Schnappschuss liefern und Unpack ihn zurueckholen. */
            err = ImportMid("MENUALT.MID");
            CHECK(err == FERR_OK && g_scoreDirty,
                  "Speichern: Import nicht als geaendert gemeldet");
            {
                MemHandle pack = NContentClass_MSG_NC_DOC_PACK(0);
                CHECK(pack != NullHandle, "Speichern: DocPack leer");
                if (pack) {
                    DumpScore(a, sizeof(a));
                    NContentClass_MSG_NC_NEW();
                    CHECK(NContentClass_MSG_NC_DOC_UNPACK(pack),
                          "Speichern: DocUnpack fehlgeschlagen");
                    DumpScore(b, sizeof(b));
                    CHECK(!strcmp(a, b),
                          "Speichern: Partitur nach Pack/Unpack anders");
                    MemFree(pack);
                }
            }
            /* Auftakt-Validierung (HeaderCheck): unmoeglicher Wert weg */
            g_scoreHeader.SH_meterNum = 4; g_scoreHeader.SH_meterDen = 4; g_scoreHeader.SH_pickup = 99;
            HeaderCheck(&g_scoreHeader);
            CHECK(g_scoreHeader.SH_pickup == 0, "Auftakt 99 nicht verworfen (%d)",
                  g_scoreHeader.SH_pickup);
        }

    /* ---- 19: Grafik-Fehlerfix (Johannes, 22.12.2026) ----
     * Ansichtssprung beim Erzeugen/Loeschen, Auswahl ohne
     * Griffe, Entf loescht nicht, Abspielen holpert
     * mehrstimmig. */
    printf("19: Grafik-Auswahl, Entf, kein Sprung, Abspielen\n");
    {
        Boolean ch[MAX_PARTS];
        word oldEv[MAX_PARTS], newEv[MAX_PARTS];
        int s, newCnt, oldCnt, vis0, bounds0;
        newScore(PR_CHOIR, 2, 4, 4, 1, "Maria-Test", "Notensatz");
        type("8d4fga|4h2a|8gahc^4d2c");
        ctl(VC_NEXT, 0); type("8f4dfd|4d2f|8efgd4f2e");
        ctl(VC_NEXT, 0); type("8d4dfd|4g2f|8cgah4d2a_");
        ctl(VC_NEXT, 0); type("8d4ddd|4g2d|8ccdd4d2d_");
        LyricsSet(0, "Ma-ri-a durch ein Dorn-wald ging\r"
                  "Was trug Ma-ri-a un-ter ih-rem Her-zen\r"
                  "Da ha-ben die Dor-nen Ro-sen ge-tra-gen",
               strlen("Ma-ri-a durch ein Dorn-wald ging\r"
                      "Was trug Ma-ri-a un-ter ih-rem Her-zen\r"
                      "Da ha-ben die Dor-nen Ro-sen ge-tra-gen"));
        g_scoreHeader.SH_staffSize = 6;
        g_curView = "view19";         /* neue Ansicht */
        Changed(TRUE);
        /* Dokumentgrenzen: einmal fuer die neue Ansicht,
         * danach bei gleicher Groesse nicht mehr. */
        bounds0 = mockSetDocBounds;
        Changed(TRUE); Changed(TRUE);
        CHECK(mockSetDocBounds == bounds0,
              "Dokumentgrenzen staendig neu gemeldet (%d)",
              mockSetDocBounds - bounds0);
        /* Kein Rollen zum Cursor bei Grafik: markiert,
         * Grafik-Aenderung (inGfxNotify) und Grafik-Werkzeug
         * lassen die Ansicht stehen, Notenarbeit rollt. */
        mockMakeVisible = 0;
        mockGfxSel = 1;
        Changed(FALSE);
        CHECK(mockMakeVisible == 0,
              "Ansicht rollt trotz Grafik-Markierung (%d)",
              mockMakeVisible);
        mockGfxSel = 0;
        inGfxNotify = TRUE;
        Changed(TRUE);              /* Objekt angelegt/geloescht */
        inGfxNotify = FALSE;
        CHECK(mockMakeVisible == 0,
              "Ansicht springt nach Grafik-Aenderung (%d)",
              mockMakeVisible);
        g_mouseMode = MM_G_ELLIPSE;
        Changed(FALSE);
        CHECK(mockMakeVisible == 0,
              "Ansicht rollt mit Grafik-Werkzeug (%d)",
              mockMakeVisible);
        g_mouseMode = MM_POINTER;
        vis0 = mockMakeVisible;
        Changed(FALSE);
        CHECK(mockMakeVisible == vis0 + 1,
              "Cursor wird bei Notenarbeit nicht gezeigt (%d)",
              mockMakeVisible - vis0);
        /* Griffe zeichnet allein die grobj-Bibliothek (2.0.2). */
        /* Cursortasten: kein Neuaufbau, nur die zwei Stellen
         * (Flackern, Wilfried, 26.12.2026). */
        g_curPart = 0;
        g_curPos = 0;
        g_selectedEvent = 0xffff;
        mockInvalidateAll = invalCount = 0;
        HandleKey((CS_CONTROL << 8) | VC_RIGHT, CF_FIRST_PRESS);
        CHECK(g_curPos == 1 && mockInvalidateAll == 0 && invalCount == 2,
              "Cursortaste: %d Aufbauten, %d Stellen",
              mockInvalidateAll, invalCount);
        /* Tasten-Tabelle: nur Entf/Pfeile/Esc fuer die Grafik */
        CHECK(GfxKeyAction((CS_CONTROL << 8) | VC_DEL, 0) == GK_DELETE,
              "Entf nicht als Loeschen erkannt");
        CHECK(GfxKeyAction((CS_CONTROL << 8) | VC_LEFT, 0) == GK_LEFT,
              "Pfeil links nicht erkannt");
        CHECK(GfxKeyAction((CS_CONTROL << 8) | VC_F5, 0) == GK_NONE,
              "F5 von Grafik geschluckt");
        CHECK(GfxKeyAction('c', 0) == GK_NONE,
              "Notenname von Grafik geschluckt");
        /* Entf loescht die Markierung, keine Note. */
        mockGfxSel = 1;
        mockGfxDeleted = 0;
        {
            word n0 = g_staffEventCount[0];
            ctl(VC_DEL, 0);
            CHECK(mockGfxDeleted == 1 && mockGfxSel == 0,
                  "Entf loescht Grafik nicht (%d/%d)",
                  mockGfxDeleted, mockGfxSel);
            CHECK(g_staffEventCount[0] == n0, "Entf loeschte eine Note");
        }
        /* F5 spielt auch mit Markierung, Esc hebt sie auf. */
        mockGfxSel = 1;
        ctl(VC_F5, 0);
        CHECK(g_playing, "F5 spielt mit Markierung nicht");
        ctl(VC_ESCAPE, 0);
        CHECK(mockGfxSel == 0 && !g_playing,
              "Esc: Markierung/Wiedergabe bleibt (%d/%d)",
              mockGfxSel, g_playing);
        /* Abspielen mehrstimmig: 4 Stimmen wechseln zugleich.
         * Ein Ausschnitt je System (2 Ebenen-Abfragen) statt
         * zwei Ausschnitte je Stimme (16 Abfragen), nichts
         * weiss geloescht, deutlich weniger Befehle. */
        for (s = 0; s < MAX_STAVES; s++) {
            ch[s] = TRUE;
            oldEv[s] = 2;
            newEv[s] = 3;
            g_playingEventPerPart[s] = 3;
        }
        g_playing = TRUE;
        mockGfxChild[0] = mockGfxChild[1] = 0;
        mockGfxDrawCalls = mockGfxDrawn = mockInkResets = 0;
        mockWhiteArea = 0; mockDrawCnt = 0;
        LockAll();
        DrawPlayChanges(1, ch, oldEv, newEv);
        UnlockAll();
        newCnt = mockDrawCnt;
        printf("   4 Stimmen zugleich: %d Befehle, %d Ebenen "
               "gefragt, %d gezeichnet, %d Ink-Zuruecksetzen, "
               "%ld weiss\n", newCnt, mockGfxDrawCalls,
               mockGfxDrawn, mockInkResets, mockWhiteArea);
        CHECK(mockGfxDrawCalls == 2,
              "Ebenen-Abfragen je Notenwechsel: %d statt 2",
              mockGfxDrawCalls);
        CHECK(mockGfxDrawn == 0, "leere Ebenen gezeichnet");
        CHECK(mockInkResets <= 2,
              "Ink-Zuruecksetzen: %d", mockInkResets);
        CHECK(mockWhiteArea == 0,
              "Uebermalen loescht %ld weiss", mockWhiteArea);
        /* Alter Weg zum Vergleich: je Stimme alt + neu */
        mockDrawCnt = 0;
        LockAll();
        for (s = 0; s < MAX_STAVES; s++) {
            drawEv(s, 2);
            drawEv(s, 3);
        }
        UnlockAll();
        oldCnt = mockDrawCnt;
        printf("   alter Weg (8 Ausschnitte): %d Befehle\n", oldCnt);
        CHECK(newCnt * 2 < oldCnt,
              "Zusammenfassen spart zu wenig (%d gegen %d)",
              newCnt, oldCnt);
        /* Grosse Ellipse vor den Noten im Ausschnitt: Ebene
         * einmal, Ausschnitt bleibt klein (Clip in ngrobj
         * begrenzt die Rasterung auf den Ausschnitt). */
        mockGfxChild[1] = 1;
        mockGfxObj[1].RD_left = -1000; mockGfxObj[1].RD_top = -1000;
        mockGfxObj[1].RD_right = 30000;
        mockGfxObj[1].RD_bottom = 30000;
        mockGfxDrawCalls = mockGfxDrawn = 0;
        LockAll();
        DrawPlayChanges(1, ch, oldEv, newEv);
        UnlockAll();
        printf("   Ellipse vorn: %d von %d Ebenen, Ausschnitt "
               "%dx%d Punkte\n", mockGfxDrawn, mockGfxDrawCalls,
               mockGfxClip[2] - mockGfxClip[0],
               mockGfxClip[3] - mockGfxClip[1]);
        CHECK(mockGfxDrawn == 1,
              "Ellipse vorn: %d statt 1 Ebene", mockGfxDrawn);
        CHECK(mockGfxClip[2] - mockGfxClip[0] < 200,
              "Ausschnitt zu breit: %d",
              mockGfxClip[2] - mockGfxClip[0]);
        mockGfxChild[0] = mockGfxChild[1] = 0;
        g_playing = FALSE;
        mockGfxSel = 0;
        g_mouseMode = MM_POINTER;
    }

    /* ---- 20: Redraw-Fix (Johannes, 22.12.2026) ----
     * Beim Grafik anklicken, duplizieren oder verschieben
     * wurde der Bildschirm gefuehlt 2-3 mal aufgebaut.
     * Gezaehlt werden die vollen Neuzeichnungen
     * (GfxInvalidateAll) des Gestenendes im Hauptmodul:
     * Frueher zeichnete Changed() einmal und der
     * Gestenende-Handler danach noch einmal; dazu kam das
     * Invalidieren in ngrobj.goc am Mausende bzw. im Befehl
     * (dort jetzt entfernt, siehe ARCHITEKTUR.md). Ziel:
     * genau ein Aufbau je Geste/Befehl. Der Schnappschuss-
     * Vergleich entscheidet: Stand gleich (Anklicken,
     * Verschieben ohne Objektzahl-Aenderung) zeichnet der
     * Handler einmal, Stand geaendert (Duplizieren,
     * Loeschen) zeichnet Changed() einmal und der Handler
     * nicht noch einmal. Dirty/Undo muessen bleiben. */
    printf("20: Redraw: ein Aufbau je Grafik-Geste\n");
    {
        int undo0;
        /* Sauberen Stand sichern (wie nach dem Laden). */
        mockGfxChild[0] = mockGfxChild[1] = 0;
        UndoClear();            /* Stapel leer: Undo zaehlbar */
        g_deferCleanSnapshot = FALSE; /* Lade-Timer ist durch */
        CleanSnapshotRefresh();
        /* Anklicken/Verschieben: Stand gleich, ein Aufbau,
         * Partitur bleibt sauber. */
        g_scoreDirty = FALSE;
        mockInvalidateAll = 0;
        GfxGestureEnd();
        printf("   Anklicken/Verschieben: %d Neuzeichnung(en)\n",
               mockInvalidateAll);
        CHECK(mockInvalidateAll == 1,
              "Anklicken: %d Neuzeichnungen statt 1",
              mockInvalidateAll);
        CHECK(!g_scoreDirty, "Anklicken macht Partitur schmutzig");
        /* Duplizieren: ein Objekt mehr, ein Aufbau, dirty
         * und ein Undo-Schritt. */
        undo0 = g_undoCount;
        g_scoreDirty = FALSE;
        mockGfxChild[1]++;
        mockInvalidateAll = 0;
        GfxGestureEnd();
        printf("   Duplizieren: %d Neuzeichnung(en)\n",
               mockInvalidateAll);
        CHECK(mockInvalidateAll == 1,
              "Duplizieren: %d Neuzeichnungen statt 1",
              mockInvalidateAll);
        CHECK(g_scoreDirty, "Duplizieren nicht als geaendert gemeldet");
        CHECK(g_undoCount == undo0 + 1,
              "Duplizieren ohne Undo-Schritt (%d statt %d)",
              g_undoCount, undo0 + 1);
        /* Loeschen (Entf): Objekt wieder weg, ein Aufbau. */
        mockGfxChild[1]--;
        mockInvalidateAll = 0;
        GfxGestureEnd();
        printf("   Loeschen: %d Neuzeichnung(en)\n",
               mockInvalidateAll);
        CHECK(mockInvalidateAll == 1,
              "Loeschen: %d Neuzeichnungen statt 1",
              mockInvalidateAll);
        /* Ebenen-Klick: Der Klick auf die andere Ebene hat
         * beim Druecken schon einmal gezeichnet (Griffe
         * sofort sichtbar, ngrobj.goc setzt redrawDone).
         * Das Gestenende darf dann nicht noch einmal
         * aufbauen, solange sich nichts geaendert hat. */
        gfxState.redrawDone = TRUE;
        mockInvalidateAll = 0;
        GfxGestureEnd();
        printf("   Ebenen-Klick: %d Neuzeichnung(en) am Ende\n",
               mockInvalidateAll);
        CHECK(mockInvalidateAll == 0,
              "Ebenen-Klick: %d Neuzeichnungen am Gestenende statt 0",
              mockInvalidateAll);
        CHECK(!gfxState.redrawDone,
              "redrawDone nach Gestenende nicht zurueckgesetzt");
    }


    /* ---- 21: KR-16 Speicher (Johannes, 22.12.2026) ----
     * Grosse Partitur (30 Seiten, vier Stimmen), Abspielen
     * und Grafik verschieben, zweites Programm parallel:
     * Hauptspeicher unter 640 K voll. Gezaehlt wird hier,
     * was der Fix messbar kleiner macht:
     * 1. Schnappschuss ueber der 64-KB-Grenze wird ohne
     *    Transferketten abgelehnt (frueher 65-KB-Block plus
     *    zwei Ketten je Gestenabschluss, dann weggeworfen).
     * 2. Anklicken/Verschieben erzeugt keine Ketten mehr
     *    (frueher voller Schnappschuss je Geste).
     * 3. Schnappschuss-Grenze SNAP_BYTES fuer sauberen Stand
     *    plus beide Stapel zusammen (frueher 96 KB nur fuer
     *    die Stapel, sauberer Stand bis 65 KB noch dazu).
     * 4. Abspielliste exakt statt zweimal 56 KB, nach dem
     *    Anhalten freigegeben. */
    printf("21: KR-16 Speicher bei grosser Partitur\n");
    {
        int tt0, i;
        dword sum;
        /* Vier Stimmen, je 1200 Viertel: Schnappschuss
         * rund 77 KB, also ueber der Blockgrenze. */
        newScore(PR_CHOIR, 0, 4, 4, 0, "Gross", "");
        for (s = 0; s < g_scoreHeader.SH_staffCount; s++) {
            StaffEnsure(s, 1200);
            for (e = 0; e < 1200; e++) {
                NEvent *evp = E(s, e);
                memset(evp, 0, sizeof *evp);
                evp->NE_duration = DU_4; evp->NE_count = 1;
                evp->NE_step[0] = (sbyte) (e % 7);
            }
            g_staffEventCount[s] = 1200;
        }
        mockGfxChild[0] = 0; mockGfxChild[1] = 1;
        UndoClear();
        g_deferCleanSnapshot = FALSE;
        tt0 = mockTransferTake;
        CleanSnapshotRefresh();
        printf("   zu grosser Schnappschuss: %d Ketten, cleanSnapshot %d\n",
               mockTransferTake - tt0, (int) g_cleanSnapshot);
        CHECK(mockTransferTake == tt0 && !g_cleanSnapshot,
              "KR-16: zu grosser Schnappschuss erzeugt Ketten");
        /* Mittlere Partitur: Schnappschuss rund 52 KB. */
        for (s = 0; s < g_scoreHeader.SH_staffCount; s++) g_staffEventCount[s] = 800;
        Changed(TRUE);              /* Satz + sauberer Stand */
        CHECK(g_cleanSnapshot && SnapshotSize(g_cleanSnapshot) > 40000,
              "KR-16: mittlerer Schnappschuss fehlt (%d)",
              g_cleanSnapshot ? SnapshotSize(g_cleanSnapshot) : 0);
        printf("   Schnappschuss %d Byte\n", SnapshotSize(g_cleanSnapshot));
        /* Anklicken/Verschieben: keine neuen Ketten, ein Aufbau */
        tt0 = mockTransferTake;
        mockInvalidateAll = 0;
        GfxGestureEnd();
        printf("   Verschieben: %d Ketten, %d Neuzeichnung(en)\n",
               mockTransferTake - tt0, mockInvalidateAll);
        CHECK(mockTransferTake == tt0,
              "KR-16: Verschieben erzeugt Transferketten");
        CHECK(mockInvalidateAll == 1,
              "KR-16: Verschieben %d Neuzeichnungen statt 1",
              mockInvalidateAll);
        /* Duplizieren: Ketten bleiben, aber sauberer Stand
         * (52 KB) plus Vorher-Stand (52 KB) liegen ueber der
         * Gesamtgrenze SNAP_BYTES - der Undo-Schritt wird
         * ehrlich hergegeben statt den Heap zu fuellen.
         * Bei normaler Partitur bleibt Undo (Abschnitt 22). */
        mockGfxChild[1]++;
        tt0 = mockTransferTake;
        GfxGestureEnd();
        printf("   Duplizieren gross: %d Ketten, Summe %lu Byte\n",
               mockTransferTake - tt0, (unsigned long) SnapTotal());
        CHECK(mockTransferTake > tt0 && SnapTotal() <= SNAP_BYTES,
              "KR-16: Duplizieren ohne Ketten oder Summe %lu zu gross",
              (unsigned long) SnapTotal());
        /* Undo-Budget: viele Schritte, Summe bleibt begrenzt */
        for (i = 0; i < 8; i++) {
            UndoPush();
            CleanSnapshotRefresh();
        }
        sum = SnapTotal();      /* sauberer Stand plus Stapel */
        printf("   Schnappschuesse: %d Schritte, Summe %lu Byte "
               "(Grenze %lu)\n",
               g_undoCount, (unsigned long) sum,
               (unsigned long) SNAP_BYTES);
        CHECK(sum <= SNAP_BYTES,
              "KR-16: Schnappschuss-Summe %lu ueber Grenze",
              (unsigned long) sum);
        /* Abspielen: Liste exakt, nach Stopp frei */
        StartPlay(FALSE);
        printf("   Abspielen: %d Eintraege, Block %d Byte\n",
               playEventCount, playListHandle ? memSize[playListHandle] : 0);
        CHECK(g_playing && playEventCount > 1000 &&
              memSize[playListHandle] == playEventCount * (int) sizeof(PEvent) &&
              memSize[playListHandle] < 56000,
              "KR-16: Abspielblock %d Byte bei %d Eintraegen",
              playListHandle ? memSize[playListHandle] : 0, playEventCount);
        StopPlay();
        CHECK(!playListHandle && !playEventCount,
              "KR-16: Abspielliste nach Stopp nicht frei");
        /* Satz-Bloecke auf Ist-Groesse geschrumpft */
        printf("   Satz: %d Spalten (Block %d), %d Systeme (Block %d)\n",
               g_layoutColumnCount, layoutColumnCapacity, g_layoutSystemCount, layoutSystemCapacity);
        CHECK(layoutColumnCapacity <= g_layoutColumnCount + 16 && layoutSystemCapacity <= g_layoutSystemCount + 8,
              "KR-16: Satz-Bloecke nicht geschrumpft (%d/%d)",
              layoutColumnCapacity, layoutSystemCapacity);
        /* Zu grosse Partitur: alte Undo-Schritte hergeben */
        for (s = 0; s < g_scoreHeader.SH_staffCount; s++) g_staffEventCount[s] = 1200;
        CleanSnapshotRefresh();
        CHECK(!g_cleanSnapshot && !g_undoCount && !g_redoCount,
              "KR-16: Undo bei zu grosser Partitur nicht frei (%d/%d)",
              g_undoCount, g_redoCount);
        mockGfxChild[0] = mockGfxChild[1] = 0;
    }

    /* ---- 22: KR-16 zweite Runde + Abspielanzeige (Johannes,
     * 22.12.2026) ----
     * Nach der ersten Runde: ein Klick ins 30-seitige Stueck
     * mit GeoWecker parallel gab KR-16, Ansicht grau; ohne
     * Wecker blieb die Abspielanzeige bei einem Drittel
     * stehen, Musik lief bis Ende. Gemessen wird hier:
     * 1. Einsatzzeiten exakt je Zeile statt viermal laengste.
     * 2. Abspielliste: ein einziger Block (Mischen im selben
     *    Block statt zweitem Block in Listengroesse), exakt
     *    ab Cursor gezaehlt (F6), geordnet, aus vor an.
     * 3. Abspiel-Tick als Einmal-Zeitgeber mit Wiederanlauf
     *    statt Dauer-Zeitgeber (Warteschlangen-Flut).
     * 4. Schnappschuss-Summe unter SNAP_BYTES, Undo bei
     *    normaler Partitur bleibt.
     * 5. Klick auf Note: kein Neuaufbau, Gestenende baut nicht
     *    noch einmal auf (redrawDone aus ngrobj.goc). */
    printf("22: KR-16 zweite Runde, Abspielanzeige\n");
    {
        int i, sorted;
        long fullBytes;
        /* 1. Ungleiche Stimmen: 1200 + 3x100 Viertel */
        newScore(PR_CHOIR, 0, 4, 4, 0, "Ungleich", "");
        for (s = 0; s < g_scoreHeader.SH_staffCount; s++) {
            word n = s ? 100 : 1200;
            StaffEnsure(s, n);
            for (e = 0; e < n; e++) {
                NEvent *evp = E(s, e);
                memset(evp, 0, sizeof *evp);
                evp->NE_duration = DU_4; evp->NE_count = 1;
                evp->NE_step[0] = (sbyte) (e % 7 - (s * 2));
            }
            g_staffEventCount[s] = n;
        }
        Changed(TRUE);
        printf("   Einsatzzeiten: Block %d Byte fuer %d Eintraege "
               "(frueher %d)\n",
               memSize[onsetTimesHandle], onsetCapacity, 4 * 1217 * 4);
        CHECK(memSize[onsetTimesHandle] < 4 * 1217 * 4 / 2,
              "KR-16: Einsatzzeiten-Block %d Byte zu gross",
              memSize[onsetTimesHandle]);
        CHECK(EventOnset(0, 1200) == 1200 * 48 &&
              EventOnset(1, 100) == 100 * 48 &&
              EventOnset(3, 50) == 50 * 48,
              "Einsatzzeiten falsch (%lu/%lu)",
              (unsigned long) EventOnset(0, 1200),
              (unsigned long) EventOnset(1, 100));

        /* 2. Ungleiche Rhythmen, Akkorde, Haltebogen: mischen */
        for (s = 0; s < g_scoreHeader.SH_staffCount; s++) {
            word n = (s == 1) ? 200 : (s == 2) ? 50 : 100;
            StaffEnsure(s, n);
            for (e = 0; e < n; e++) {
                NEvent *evp = E(s, e);
                memset(evp, 0, sizeof *evp);
                evp->NE_duration = (s == 1) ? DU_8 : (s == 2) ? DU_2 : DU_4;
                evp->NE_count = (e % 10 == 0) ? 2 : 1;
                evp->NE_step[0] = (sbyte) (e % 7 - (s * 2));
                evp->NE_step[1] = (sbyte) (evp->NE_step[0] + 2);
                if (e % 25 == 0) evp->NE_flags |= EF_TIE;
            }
            g_staffEventCount[s] = n;
        }
        Changed(TRUE);
        mockAllocCalls = 0; mockAllocBytes = 0;
        mockTickTimers = 0;
        StartPlay(FALSE);
        fullBytes = mockAllocBytes;
        printf("   Abspielen: %d Eintraege, %d Belegung(en), "
               "%ld Byte\n", playEventCount, mockAllocCalls, fullBytes);
        CHECK(g_playing && mockAllocCalls == 1,
              "KR-16: Abspielen %d Belegungen statt 1 (zweiter Block?)",
              mockAllocCalls);
        CHECK(fullBytes == (long) playEventCount * (long) sizeof(PEvent),
              "KR-16: Abspielblock %ld Byte bei %d Eintraegen",
              fullBytes, playEventCount);
        sorted = 1;
        {
            PEvent *pp = (PEvent *) MemLock(playListHandle);
            for (i = 1; i < playEventCount; i++) {
                if (pp[i].PE_time < pp[i - 1].PE_time) sorted = 0;
                if (pp[i].PE_time == pp[i - 1].PE_time &&
                    pp[i - 1].PE_status == EV_ON && pp[i].PE_status == EV_OFF)
                    sorted = 0;     /* aus muss vor an kommen */
            }
            MemUnlock(playListHandle);
        }
        CHECK(sorted, "Abspielliste nicht geordnet (aus vor an)");
        /* 3. Einmal-Zeitgeber mit Wiederanlauf */
        CHECK(mockTickTimers == 1 &&
              mockTickTimerType == TIMER_EVENT_ONE_SHOT,
              "Abspiel-Tick kein Einmal-Zeitgeber (%d/%d)",
              mockTickTimers, mockTickTimerType);
        mockTime += 10;
        NContentClass_MSG_NC_TICK();
        CHECK(mockTickTimers == 2 && g_playing,
              "Abspiel-Tick stellt sich nicht wieder (%d)",
              mockTickTimers);
        StopPlay();
        NContentClass_MSG_NC_TICK();
        CHECK(mockTickTimers == 2 && !g_playing,
              "Abspiel-Tick laeuft nach Stopp weiter (%d)",
              mockTickTimers);
        /* F6 nahe am Ende: Liste nur fuer den Rest */
        g_curPart = 0; g_curPos = 90;
        mockAllocCalls = 0; mockAllocBytes = 0;
        StartPlay(TRUE);
        printf("   F6 bei 90/100: %d Eintraege, %ld Byte "
               "(voll %ld)\n", playEventCount, mockAllocBytes, fullBytes);
        CHECK(g_playing && mockAllocCalls == 1 &&
              mockAllocBytes < fullBytes / 2,
              "KR-16: F6-Liste %ld Byte, nicht nur der Rest",
              mockAllocBytes);
        StopPlay();

        /* 4. Normale Partitur: Undo bleibt, Summe begrenzt */
        newScore(PR_TREBLE, 0, 4, 4, 0, "Klein", "");
        type("4cdef|4gabc");
        for (i = 0; i < 20; i++) {
            UndoPush();
            CleanSnapshotRefresh();
        }
        printf("   Klein: %d Undo-Schritte, Summe %lu Byte\n",
               g_undoCount, (unsigned long) SnapTotal());
        CHECK(SnapTotal() <= SNAP_BYTES && g_undoCount >= 5,
              "Undo bei kleiner Partitur weg (%d Schritte, %lu Byte)",
              g_undoCount, (unsigned long) SnapTotal());
        DoUndo();
        CHECK(g_staffEventCount[0] == 8, "Rueckgaengig klein geht nicht (%d)",
              g_staffEventCount[0]);
        Changed(TRUE);

        /* 4b. Rueckgaengig bleibt am Ort der Aenderung (2.1.4) */
        newScore(PR_TREBLE, 0, 4, 4, 0, "Ort", "");
        for (i = 0; i < 10; i++) type("4cdefgabc");
        CleanSnapshotRefresh();                 /* Cursor am Ende: 80 */
        g_curPos = 5;
        type("8e");                             /* vorn einfuegen */
        CHECK(g_staffEventCount[0] == 81, "Ort: Einfuegen (%d)", g_staffEventCount[0]);
        DoUndo();
        CHECK(g_staffEventCount[0] == 80 && g_curPos == 5 && !g_undoKeepView,
              "Ort: Rueckgaengig, Cursor %d statt 5", g_curPos);
        Changed(TRUE);
        g_curPos = 70;
        DoRedo();
        CHECK(g_staffEventCount[0] == 81 && g_curPos == 6 && !g_undoKeepView,
              "Ort: Wiederholen, Cursor %d statt 6", g_curPos);
        Changed(TRUE);
        CHECK(!g_undoKeepView, "Ort: Merker nicht zurueckgesetzt");
        /* nur Grafik: Cursor und Ansicht bleiben */
        g_curPos = 80; CleanSnapshotRefresh(); g_curPos = 9;
        UndoPush(); CleanSnapshotRefresh();
        DoUndo();
        CHECK(g_curPos == 9 && g_undoKeepView, "Ort: Grafik, Cursor %d, Merker %d",
              g_curPos, g_undoKeepView);
        Changed(TRUE);

        /* 4c. Weitere Strophen als Textrahmen (2.2, nverse.goc) */
        {
            VerseBox v[VERSE_FRAMES];
            static char lang[2000];
            char t1[] = "\r2. Alle Voegel\rsind schon da\r  \r\r3. Wie sie alle\rlustig sind\r";
            word a, k, m;

            m = VersesSplit(t1, strlen(t1), v);
            CHECK(m == 2 && !strncmp(t1 + v[0].VB_start, "2. Alle", 7) &&
                  v[0].VB_len == 28 && !strncmp(t1 + v[1].VB_start, "3. Wie", 6) &&
                  v[1].VB_len == 27,
                  "Strophen: %d, Laengen %d/%d", m, v[0].VB_len, v[1].VB_len);
            CHECK(VersesSplit("\r \r", 3, v) == 0, "Strophen: leerer Text");
            /* lange Strophe: kein Zeichen ausser Zeilenenden faellt weg */
            for (k = 0; k < 1900; k++) lang[k] = (k % 40 == 39) ? '\r' : 'a';
            m = VersesSplit(lang, 1900, v);
            for (a = 0, k = 0; k < m; k++) {
                word q;
                CHECK(v[k].VB_len <= GTEXT_MAX, "Strophen: Rahmen zu lang");
                for (q = 0; q < v[k].VB_len; q++) a += lang[v[k].VB_start + q] == 'a';
            }
            CHECK(m == 3 && a == 1900 - 47, "Strophen: lang %d Rahmen, %d Zeichen", m, a);
            for (k = 0; k < 1900; k++) lang[k] = 'a';
            m = VersesSplit(lang, 1900, v);
            for (a = 0, k = 0; k < m; k++) a += v[k].VB_len;
            CHECK(m == 3 && a == 1900, "Strophen: eine Zeile %d Rahmen, %d", m, a);

            newScore(PR_TREBLE, 0, 4, 4, 0, "Strophen", "");
            type("4cdef|4gabc");
            mockVerses = 0; mockLowest = 0;
            CHECK(VersesPlace(t1, strlen(t1)) == VP_OK && mockVerses == 2 &&
                  mockVerse[0].VB_y >= g_layoutSystems[g_layoutSystemCount - 1].SY_bottom &&
                  mockVerse[1].VB_x >= mockVerse[0].VB_x + mockVerse[0].VB_w &&
                  mockVerse[1].VB_y == mockVerse[0].VB_y,
                  "Strophen: Lage falsch");
            /* darunter weiter, wenn dort schon Strophen stehen */
            mockLowest = PageTop(0) + 500; mockVerses = 0;
            VersesPlace(t1, strlen(t1));
            CHECK(mockVerse[0].VB_y > 500 * UNITS_PER_POINT, "Strophen: ueber alten Rahmen");
            /* Seite voll: bleibt auf dem Papier und sagt es */
            mockLowest = PageTop(0) + PageHeightPt() - 40; mockVerses = 0;
            CHECK(VersesPlace(t1, strlen(t1)) == VP_FULL &&
                  mockVerse[0].VB_y + mockVerse[0].VB_h <= PG_H - MG_B,
                  "Strophen: ueber den Blattrand");
            mockLowest = 0;
        }

        /* 4d. Akkorde und Wiederholungen (2.3, nmarks.goc) */
        {
            /* Ablauf: je Fall Takte mit Zeichen und erwartete Folge */
            static const struct { byte f[6]; const char *want; } pl[] = {
                { { 0, 0, 0, 0 }, "0123" },
                { { 0, MB_END, 0, 0 }, "010123" },
                { { 0, MB_START, MB_END, 0 }, "012123" },
                { { MB_START, MB_VOLTA1 | MB_END, MB_VOLTA2, 0 }, "01023" },
                { { MB_START, MB_VOLTA1, MB_VOLTA1 | MB_END, MB_VOLTA2 }, "01203" },
                { { MB_START | MB_END, MB_START | MB_END, 0, MB_END }, "001123" "23" },
                { { 0, MB_FINE, 0, MB_DC }, "012301" },
                { { 0, 0, 0, MB_DC }, "01230123" },
                { { MB_START, MB_END | MB_FINE, 0, MB_DC }, "01012301" },
                { { MB_START, MB_VOLTA1 | MB_END, MB_VOLTA2 | MB_FINE, MB_DC }, "0102302" },
                { { 0, 0, MB_VOLTA1 | MB_END, MB_VOLTA2 | MB_END }, "012013" },
            };
            char got[64], names[80];
            word c, b, g, x, n2;
            Mark m;
            for (c = 0; c < sizeof(pl) / sizeof(pl[0]); c++) {
                newScore(PR_TREBLE, 0, 4, 4, 0, "Plan", "");
                type("4cdefgabccdefgabc");      /* 4 Takte */
                for (b = 0; b < 4; b++)
                    if (pl[c].f[b]) BarMarksPut(b * 192, b * 192 + 192, pl[c].f[b]);
                Relayout();
                PlanBuild(0);
                for (g = 0, x = 0; g < g_playSegCount; g++) {
                    dword t = g_playSegs[g].PS_from;
                    CHECK(g_playSegs[g].PS_at == (dword) x * 192, "Plan %d: Zeit", c);
                    for (; t < g_playSegs[g].PS_to; t += 192) got[x++] = (char) ('0' + t / 192);
                }
                got[x] = 0;
                CHECK(!strcmp(got, pl[c].want), "Plan %d: %s statt %s", c, got, pl[c].want);
                for (b = 0; b < 4; b++)
                    CHECK(BarMarksGet(b * 192, b * 192 + 192) == pl[c].f[b], "Plan %d: Takt %d", c, b);
                /* MIDI ausschreiben und wieder einlesen */
                {
                    char before[8000], after[8000];
                    FileHandle fh;
                    if (c == 3) { strcpy(m.MK_chord, "Am7"); m.MK_bar = 0; MarkPut(0, 6, &m); Relayout(); }
                    DumpScore(before, sizeof(before));
                    fh = FileCreate("WDH.MID", 0, 0);
                    CHECK(NContentClass_MSG_NC_WRITE_MIDI(fh), "Plan %d: MIDI schreiben", c);
                    FileClose(fh, 0);
                    fh = FileOpen("WDH.MID", 0);
                    CHECK(!NContentClass_MSG_NC_IMPORT_MIDI(fh), "Plan %d: MIDI lesen", c);
                    FileClose(fh, 0);
                    DumpScore(after, sizeof(after));
                    CHECK(!strcmp(before, after), "Plan %d: MIDI-Rundlauf\n%s\n%s", c, before, after);
                    for (b = 0; b < 4; b++)
                        CHECK(BarMarksGet(b * 192, b * 192 + 192) == pl[c].f[b], "Plan %d: MIDI Takt %d", c, b);
                    if (c == 3) { MarkGet(0, 6, &m); CHECK(!strcmp(m.MK_chord, "Am7"), "MIDI: Akkord weg"); }
                }
            }
            /* Akkorde transponieren */
            {
                static const struct { const char *a; sbyte st, se; Boolean de; const char *b; } tr[] = {
                    { "C", 1, 2, TRUE, "D" }, { "Am7", 1, 2, TRUE, "Hm7" }, { "Am7", 1, 2, FALSE, "Bm7" },
                    { "F", 1, 2, TRUE, "G" }, { "B", 1, 2, TRUE, "C" }, { "H7", 1, 1, TRUE, "C7" },
                    { "G/H", 1, 2, TRUE, "A/C#" }, { "Fis", 1, 1, TRUE, "G" }, { "Es", 1, 2, TRUE, "F" },
                    { "Esus4", 1, 2, TRUE, "F#sus4" }, { "Asus2", 1, 1, TRUE, "Bsus2" }, { "am", -1, -2, TRUE, "gm" },
                    { "Bb", 1, 2, FALSE, "C" }, { "F", 3, 5, FALSE, "Bb" }, { "F", 3, 5, TRUE, "B" },
                    { "D/F#", -1, -2, TRUE, "C/E" }, { "As", 1, 1, TRUE, "A" }, { "Cis", 0, 0, TRUE, "Cis" },
                    { "N.C.", 1, 2, TRUE, "N.C." }, { "Dm", 6, 11, TRUE, "C#m" }, { "Dim", 1, 2, TRUE, "Eim" },
                    { "Gmaj7", 7, 12, TRUE, "Gmaj7" }, { "", 1, 2, TRUE, "" },
                };
                char ch[CHORD_MAX + 1];
                for (c = 0; c < sizeof(tr) / sizeof(tr[0]); c++) {
                    memset(ch, 0, sizeof(ch)); strcpy(ch, tr[c].a);
                    ChordTranspose(ch, tr[c].st, tr[c].se, tr[c].de);
                    CHECK(!strcmp(ch, tr[c].b), "Akkord %s: %s statt %s", tr[c].a, ch, tr[c].b);
                }
                /* alle Toene durch alle Intervalle und zurueck: gleicher Klang */
                for (c = 0; c < 7; c++) for (b = 0; b < NTI; b++) for (g = 0; g < 2; g++) {
                    static const char *rn[7] = { "C", "Dm", "E7", "F", "G", "A", "H" };
                    sword st1, se1; sbyte ky;
                    memset(ch, 0, sizeof(ch)); strcpy(ch, rn[c]);
                    ky = TransPlan((byte) b, (Boolean) g, 0, TRUE, &st1, &se1); (void) ky;
                    ChordTranspose(ch, st1, se1, TRUE);
                    ChordTranspose(ch, -st1, -se1, TRUE);
                    CHECK(!strcmp(ch, rn[c]) || strlen(ch) > strlen(rn[c]), "Akkord hin/zurueck %s: %s", rn[c], ch);
                }
            }
            /* Tabelle: gleiche Eintraege nur einmal, Rundlauf im Dokument */
            newScore(PR_TREBLE, 0, 4, 4, 0, "Akkorde", "");
            for (b = 0; b < 40; b++) type("4cdefgabc");
            for (b = 0; b < 320; b++) {
                memset(&m, 0, sizeof(m)); sprintf(m.MK_chord, "%c%d", 'C' + b % 4, b % 5);
                CHECK(MarkPut(0, b, &m), "Tabelle: Platz");
            }
            CHECK(g_markCount == 20, "Tabelle: %d Eintraege statt 20", g_markCount);
            for (b = 0; b < 230; b++) {
                memset(&m, 0, sizeof(m)); sprintf(m.MK_chord, "X%d", b);
                CHECK(MarkPut(0, b, &m), "Tabelle: Aufraeumen bei %d (%d)", b, g_markCount);
            }
            for (b = 0; b < 230; b++) {
                MarkGet(0, b, &m); sprintf(names, "X%d", b);
                CHECK(!strcmp(m.MK_chord, names), "Tabelle: %s statt %s", m.MK_chord, names);
            }
            {
                MemHandle h; word old = g_markCount;
                Relayout();
                h = NContentClass_MSG_NC_DOC_PACK(0);
                ScoreInit(); Relayout();
                CHECK(g_markCount == 0, "Neu: Tabelle nicht leer");
                CHECK(NContentClass_MSG_NC_DOC_UNPACK(h), "Dokument lesen");
                MarkGet(0, 17, &m);
                CHECK(g_markCount == old && !strcmp(m.MK_chord, "X17"), "Dokument: %d, %s", g_markCount, m.MK_chord);
                MemFree(h);
            }
            {
                FileHandle fh = FileCreate("AKK.NOT", 0, 0); word old = g_markCount;
                CHECK(NContentClass_MSG_NC_WRITE_FILE(fh), "NOT schreiben"); FileClose(fh, 0);
                ScoreInit(); Relayout();
                fh = FileOpen("AKK.NOT", 0);
                CHECK(!NContentClass_MSG_NC_READ_FILE(fh), "NOT lesen"); FileClose(fh, 0);
                MarkGet(0, 200, &m);
                CHECK(g_markCount == old && !strcmp(m.MK_chord, "X200"), "NOT: %d, %s", g_markCount, m.MK_chord);
            }
            /* Einfuegen, Loeschen, Rueckgaengig: Zeichen wandern mit */
            newScore(PR_TREBLE, 0, 4, 4, 0, "Wandern", "");
            type("4cdefgabccdef");
            strcpy(m.MK_chord, "G7"); m.MK_bar = 0; MarkPut(0, 5, &m);
            BarMarksPut(192, 384, MB_START); Relayout(); CleanSnapshotRefresh();
            g_curPos = 2; type("8e");
            MarkGet(0, 6, &m); CHECK(!strcmp(m.MK_chord, "G7"), "Wandern: Einfuegen");
            DoUndo(); Changed(TRUE);
            MarkGet(0, 5, &m); CHECK(!strcmp(m.MK_chord, "G7") && BarMarksGet(192, 384) == MB_START, "Wandern: Rueckgaengig");
            DeleteEvent(4);
            CHECK(BarMarksGet(192, 384) == MB_START, "Wandern: Loeschen nimmt Wiederholung mit");
            n2 = g_layoutSystemCount;
            Transpose(TI_MAJ2, FALSE, TW_SCORE);
            MarkGet(0, 4, &m); CHECK(!strcmp(m.MK_chord, "A7"), "Transponieren: %s", m.MK_chord);
            /* Akkorde nebeneinander laufen nicht ineinander */
            newScore(PR_TREBLE, 0, 4, 4, 0, "Eng", "");
            type("8cdefgabc");
            for (b = 0; b < 8; b++) { memset(&m, 0, sizeof(m)); strcpy(m.MK_chord, "Gsus4/Fis"); MarkPut(0, b, &m); }
            Relayout(); LockAll();
            for (b = 1; b < 8; b++) {
                sword w = ColumnX(SystemAt(ONSET(0, b)), ONSET(0, b)) - ColumnX(SystemAt(ONSET(0, b - 1)), ONSET(0, b - 1));
                CHECK(w >= SyllableWidth("Gsus4/Fis", 9, ChordPt()) * 9 / 10 || SystemAt(ONSET(0, b)) != SystemAt(ONSET(0, b - 1)),
                      "Akkorde zu eng: %d", w);
            }
            UnlockAll();
            /* Seiten zum Ansehen: out/wdh_klavier, out/wdh_chor */
            {
                static const byte pr[2] = { PR_PIANO, PR_CHOIR };
                static const char *cn[8] = { "C", "G7", "Am", "F", "Dm7", "G/H", "Esus4", "Fis" };
                for (c = 0; c < 2; c++) {
                    newScore(pr[c], 2, 4, 4, 0, c ? "Chor" : "Klavier", "");
                    for (x = 0; x < g_scoreHeader.SH_staffCount; x++) {
                        g_curPart = (byte) x; g_curPos = 0;
                        for (b = 0; b < 12; b++) type(b % 3 ? "4cdef" : "8gagfedcd");
                    }
                    for (b = 0; b < g_staffEventCount[0]; b += 3) {
                        memset(&m, 0, sizeof(m)); strcpy(m.MK_chord, cn[b / 3 % 8]); MarkPut(0, b, &m);
                    }
                    for (b = 0; b < 12; b++) {
                        static const byte ff[12] = { MB_START, 0, MB_VOLTA1 | MB_END, MB_VOLTA2, MB_START, MB_END,
                                                     MB_START, MB_END | MB_FINE, MB_START, MB_VOLTA1, MB_VOLTA1 | MB_END, MB_VOLTA2 | MB_DC };
                        if (ff[b]) BarMarksPut(b * 192, b * 192 + 192, ff[b]);
                    }
                    g_curPart = 0; g_curPos = 0;
                    Changed(TRUE);
                    snap(c ? "wdh_chor" : "wdh_klavier", 0, 1.6, FALSE);
                }
            }
            printf("   Akkorde und Wiederholungen: geprueft\n");
        }

        /* 5. Klick auf Note: nur die alte und neue Stelle */
        settingPreview = 0;
        mockGfxChild[0] = mockGfxChild[1] = 0;
        mockInvalidateAll = 0;
        LockAll();
        {
            sword x = DOC_M + ColumnX(0, 0) / UNITS_PER_POINT;
            sword y = PageTop(0) + (g_layoutSystems[0].SY_staffY[0] + g_staffLineSpacing * 2) / UNITS_PER_POINT;
            Boolean hit;
            UnlockAll();
            hit = NoteMouseDown(x, y, 0);
            CHECK(hit && mockInvalidateAll == 0,
                  "Klick: %d Aufbauten statt 0", mockInvalidateAll);
            /* ngrobj.goc setzt redrawDone nach dem Klick ohne
             * Grafiktreffer; das Gestenende darf dann nicht
             * noch einmal alles invalidieren. */
            gfxState.redrawDone = TRUE;
            GfxGestureEnd();
            CHECK(mockInvalidateAll == 0,
                  "Klick: Gestenende baut noch einmal auf (%d)",
                  mockInvalidateAll);
        }
    }


    /* ---- 23: Lange Partitur ueber 30 Seiten (Johannes,
     * 22.12.2026) ----
     * MIDI-Import mit 102 Takten, vier Stimmen: Das Liedblatt
     * hoerte nach 30 Seiten auf, Noten zu schreiben, das
     * Abspielen lief weiter. Ursache: MAXPAGES 30 und die
     * 16-Bit-Dokumenthoehe (A4 hoch hoechstens 38 Seiten
     * untereinander). Jetzt stehen die Seiten bei Bedarf in
     * mehreren Spalten nebeneinander: erste Spalte wie
     * bisher, Fortsetzung rechts daneben. Geprueft wird mit
     * einer erzeugten Partitur gleicher Groessenordnung
     * (4 Stimmen, je 1400 Sechzehntel = 87,5 Takte):
     * alle Systeme/Seiten da, Dokumentmasse in 16 Bit,
     * Maus auf der letzten Seite, Zeichnen nur der
     * sichtbaren Seite, Speichern/Wiedereroeffnen,
     * Abspielliste vollstaendig, A3 hoch mit 27 Zeilen. */
    printf("23: Lange Partitur, Seiten in Spalten\n");
    {
        word pages0, sys0;
        HitInfo h;
        int hit;
        sword hx, hy;
        newScore(PR_CHOIR, 1, 4, 4, 0, "Lang", "");
        for (s = 0; s < g_scoreHeader.SH_staffCount; s++) {
            StaffEnsure(s, 1400);
            for (e = 0; e < 1400; e++) {
                NEvent *evp = E(s, e);
                memset(evp, 0, sizeof *evp);
                evp->NE_duration = DU_16;
                if (s == 0) {           /* nur Stimme 1 klingt */
                    evp->NE_count = 1;
                    evp->NE_step[0] = (sbyte) (e % 7);
                } else {
                    evp->NE_flags = EF_REST;
                }
            }
            g_staffEventCount[s] = 1400;
        }
        Changed(TRUE);
        pages0 = g_pageCount;
        sys0 = g_layoutSystemCount;
        printf("   %d Systeme, %d Seiten, %d Spalten, "
               "Dokument %d x %d, Satzspalten %d, scoreTooLong %d\n",
               g_layoutSystemCount, g_pageCount, PageColumns(), DocumentWidth(), DocumentHeight(),
               g_layoutColumnCount, scoreTooLong);
        CHECK(g_pageCount > 38 && !scoreTooLong,
              "Lang: nur %d Seiten, scoreTooLong %d", g_pageCount, scoreTooLong);
        CHECK(PageColumns() == 2 && DocumentHeight() <= 32767 &&
              DocumentWidth() == DOC_M * 2 + 2 * PageWidthPt() + PAGE_GAP,
              "Lang: Spalten %d, Dokument %d x %d",
              PageColumns(), DocumentWidth(), DocumentHeight());
        CHECK(PageLeft(0) == DOC_M && PageTop(0) == DOC_M &&
              PageLeft(37) == DOC_M &&
              PageTop(37) == DOC_M + 37 * (PageHeightPt() + PAGE_GAP) &&
              PageLeft(38) == DOC_M + PageWidthPt() + PAGE_GAP &&
              PageTop(38) == DOC_M,
              "Lang: Seitenlage falsch (%d/%d, %d/%d)",
              PageLeft(37), PageTop(37), PageLeft(38), PageTop(38));
        LockAll();
        CHECK(g_layoutSystems[g_layoutSystemCount - 1].SY_page == g_pageCount - 1,
              "Lang: letztes System auf Seite %d statt %d",
              g_layoutSystems[g_layoutSystemCount - 1].SY_page, g_pageCount - 1);
        /* Maus auf dem letzten System (zweite Spalte) */
        hx = PageLeft(g_layoutSystems[g_layoutSystemCount - 1].SY_page) +
             ColumnX(g_layoutSystemCount - 1, g_layoutSystems[g_layoutSystemCount - 1].SY_start) / UNITS_PER_POINT;
        hy = PageTop(g_layoutSystems[g_layoutSystemCount - 1].SY_page) +
             (g_layoutSystems[g_layoutSystemCount - 1].SY_staffY[0] + g_staffLineSpacing * 2) / UNITS_PER_POINT;
        UnlockAll();
        hit = HitTest(hx, hy, &h);
        printf("   Maus letztes System: Treffer %d, "
               "Ereignis %d, Stelle %d\n", hit, h.eventIndex, h.pos);
        CHECK(hit && h.pos > 1300,
              "Lang: Maus auf letzter Seite trifft nicht "
              "(hit %d, Stelle %d)", hit, h.pos);
        /* Zeichnen: Maske nur auf Seite 39 (zweite Spalte)
         * darf nicht alle Seiten aufbauen */
        mockMaskL = PageLeft(38);
        mockMaskT = PageTop(38);
        mockMaskR = mockMaskL + PageWidthPt();
        mockMaskB = mockMaskT + PageHeightPt();
        mockDrawCnt = 0;
        NScoreClass_MSG_VIS_DRAW(1);
        printf("   Zeichnen Seite 39 allein: %d Befehle\n",
               mockDrawCnt);
        CHECK(mockDrawCnt > 50 && mockDrawCnt < 2000,
              "Lang: Seite 39 zeichnet %d Befehle", mockDrawCnt);
        mockMaskL = mockMaskT = -30000;
        mockMaskR = mockMaskB = 30000;
        snap("23-letzte-seite", g_pageCount - 1, 1.0, TRUE);
        /* Abspielen: Stimme 1 vollstaendig bis ans Ende */
        BuildPlay(0, 0);
        printf("   Abspielliste: %d Eintraege\n", playEventCount);
        CHECK(playEventCount == 2800,
              "Lang: Abspielliste %d statt 2800 Eintraege", playEventCount);
        if (playListHandle) MemFree(playListHandle);
        playListHandle = NullHandle;
        playEventCount = 0;
        /* Speichern und wieder oeffnen: alles noch da */
        fh = FileCreate("LANG.NOT", 0, 0);
        CHECK(NContentClass_MSG_NC_WRITE_FILE(fh),
              "Lang: Speichern fehlgeschlagen");
        FileClose(fh, 0);
        NContentClass_MSG_NC_NEW();
        fh = FileOpen("LANG.NOT", 0);
        {
            word err = NContentClass_MSG_NC_READ_FILE(fh);
            CHECK(err == FERR_OK && g_pageCount == pages0 &&
                  g_layoutSystemCount == sys0 && g_staffEventCount[0] == 1400 &&
                  g_staffEventCount[3] == 1400 && PageColumns() == 2,
                  "Lang: nach Wiedereroeffnen %d Seiten, "
                  "%d Systeme, Ereignisse %d/%d (err %d)",
                  g_pageCount, g_layoutSystemCount, g_staffEventCount[0], g_staffEventCount[3], err);
        }
        FileClose(fh, 0);
        /* A3 hochkant: 27 Seiten je Spalte, Hoehe bleibt
         * in 16 Bit, Spaltenzahl waechst entsprechend */
        g_scoreHeader.SH_pageFormat = PF_A3P;
        Changed(TRUE);
        printf("   A3 hoch: %d Seiten, %d Spalten, "
               "Dokument %d x %d\n",
               g_pageCount, PageColumns(), DocumentWidth(), DocumentHeight());
        CHECK(MaxRows() == 27 && DocumentHeight() <= 32767 &&
              PageLeft(27) == DOC_M + PageWidthPt() + PAGE_GAP &&
              PageTop(27) == DOC_M,
              "Lang A3: Zeilen %d, Dokument %d x %d",
              MaxRows(), DocumentWidth(), DocumentHeight());
        g_scoreHeader.SH_pageFormat = PF_A4P;
        Changed(TRUE);
        /* Abspielliste ueber der alten Grenze 7000:
         * 1300 Akkorde zu 3 Toenen = 7800 Eintraege,
         * Block 62400 Byte, noch unter 64 KB */
        newScore(PR_TREBLE, 0, 4, 4, 0, "Akkorde", "");
        StaffEnsure(0, 1300);
        for (e = 0; e < 1300; e++) {
            NEvent *evp = E(0, e);
            memset(evp, 0, sizeof *evp);
            evp->NE_duration = DU_4;
            evp->NE_count = 3;
            evp->NE_step[0] = 0;
            evp->NE_step[1] = 2;
            evp->NE_step[2] = 4;
        }
        g_staffEventCount[0] = 1300;
        Changed(TRUE);
        BuildPlay(0, 0);
        printf("   Akkorde: Abspielliste %d Eintraege, "
               "Block %d Byte\n",
               playEventCount, playListHandle ? memSize[playListHandle] : 0);
        CHECK(playEventCount == 7800 && MAXPEV >= 7800,
              "Akkorde: Abspielliste %d statt 7800", playEventCount);
        if (playListHandle) MemFree(playListHandle);
        playListHandle = NullHandle;
        playEventCount = 0;
    }

    /* ---- 24. Kleine Werkzeug-Gruppen + Werkzeuge zeigen ----
     * (22.12.2026, Johannes: eigene Werkzeuge einrichten,
     * Konfiguration speichern, Leisten ein-/ausblenden; danach:
     * Werkzeuge in kleinere Gruppen zerlegen, die im
     * schwebenden Werkzeugkasten umbrechen, wenn man ihn
     * schmaler zieht.) Im Host pruefbar: die Anmeldung der
     * sechs Steuerungen (3/5/1/1/2/3 Werkzeuge, Bits je Gruppe
     * ohne Luecke, Vorgabe alle, je ein INI-Schluessel) und
     * die Leisten-Maske aus Benutzerebene + "zeigen". Das
     * echte Einrichten/Speichern/Umbrechen prueft Basebox. */
    {
        static const struct {
            word n;             /* Werkzeuge in der Gruppe */
            word all;           /* Vorgabe-Maske: alle zeigen */
            const char *key;    /* INI-Schluessel der Gruppe */
        } grp[6] = {
            { 3, 0x07, "NoteTools"  },  /* Notenwerte */
            { 5, 0x1f, "SignTools"  },  /* Zeichen und Pause */
            { 2, 0x03, "PlayTools"  },  /* Abspielen */
            { 3, 0x07, "LineTools"  }   /* Linien */
        };
        GenControlBuildInfo info;
        word g, i, total = 0;

        for (g = 0; g < 4; g++) {
            word mask = 0;

            mockSelf.NNCI_group = g;
            NNoteControlClass_MSG_GEN_CONTROL_GET_INFO(&info);
            printf("   Werkzeug-Gruppe %d: %d Stueck, Vorgabe "
                   "0x%x, INI-Schluessel %s\n", g,
                   info.GCBI_toolCount, info.GCBI_toolFeatures,
                   info.GCBI_initFileKey);
            CHECK(info.GCBI_toolCount == grp[g].n &&
                  info.GCBI_toolFeaturesCount == grp[g].n &&
                  info.GCBI_toolFeatures == grp[g].all &&
                  !strcmp(info.GCBI_initFileKey, grp[g].key),
                  "Werkzeuge: Anmeldung Gruppe %d falsch "
                  "(%d/%d, 0x%x, %s)", g, info.GCBI_toolCount,
                  info.GCBI_toolFeaturesCount,
                  info.GCBI_toolFeatures, info.GCBI_initFileKey);
            for (i = 0; i < info.GCBI_toolCount; i++) {
                CHECK(info.GCBI_toolList[i].GCCI_featureMask ==
                          (word) (1 << i) &&
                      info.GCBI_toolList[i].GCCI_flags ==
                          GCCF_IS_DIRECTLY_A_FEATURE,
                      "Werkzeuge: Gruppe %d Bit %d ist 0x%x statt "
                      "0x%x (Luecke legt die Steuerung lahm)", g, i,
                      info.GCBI_toolList[i].GCCI_featureMask, 1 << i);
                mask |= info.GCBI_toolList[i].GCCI_featureMask;
            }
            CHECK(mask == grp[g].all,
                  "Werkzeuge: Gruppe %d Maske 0x%x statt 0x%x",
                  g, mask, grp[g].all);
            total += info.GCBI_toolCount;
        }
        CHECK(total == 13,
              "Werkzeuge: %d statt 13", total);
        /* Ausgeblendetes Werkzeug ansprechen darf nichts tun
         * (im Host gibt es keinen duplizierten Block) */
        CHECK(NoteToolObj(0, 0, NFEAT_DUR) == 0,
              "Werkzeuge: NoteToolObj ohne Block nicht 0");
        /* Klick aufs schon markierte Werkzeug meldet "nichts
         * gewaehlt" (-1): Das alte Werkzeug muss gelten bleiben */
        g_mouseMode = MM_NOTE;
        NProcessClass_MSG_NC_SET_MOUSE(0xffff);
        CHECK(g_mouseMode == MM_NOTE,
              "Werkzeuge: Abwaehlen hat Werkzeug auf %d gesetzt",
              g_mouseMode);
        g_mouseMode = MM_POINTER;
        /* Leisten: zeigen-Maske und Benutzerebene zusammen */
        settingUserLevel = 2; settingShowBars = 7;
        CHECK(ApplyBars() == 7, "Leisten: alle zeigen != 7");
        NProcessClass_MSG_NC_SET_SHOW_BARS(15);
        CHECK(settingShowBars == 15 && ApplyBars() == 15, "Leisten: linke fehlt");
        settingUserLevel = 0;
        CHECK(ApplyBars() == 11, "Leisten: linke haengt an der Benutzerebene");
        settingUserLevel = 2;
        settingShowBars = 2;
        CHECK(ApplyBars() == 2, "Leisten: nur Notenleiste != 2");
        settingShowBars = 7; settingUserLevel = 1;
        CHECK(ApplyBars() == 3,
              "Leisten: Grafikleiste trotz Ebene 1 sichtbar");
        settingShowBars = 0; settingUserLevel = 2;
        CHECK(ApplyBars() == 0, "Leisten: keine zeigen != 0");
        NProcessClass_MSG_NC_SET_SHOW_BARS(5);
        CHECK(settingShowBars == 5 && ApplyBars() == 5,
              "Leisten: Auswahl 5 nicht uebernommen (%d)",
              settingShowBars);
        settingShowBars = 7; settingUserLevel = 2;
        ApplyBars();
        /* gespeicherte Leisten: aus 2.8 fehlt die fuenfte; bis 2.11 waren
         * 11/12 Basis- und Zeichenwerkzeuge, 7 die der Bibliothek */
        {
            static const byte old[] = { 0x80, 0x81, 0xff, 0x8b, 0x8c, 0x8d, 0xff, 0xff, 0x8e, 0x87, 0xff };
            static const byte neu[] = { 0x80, 0x81, 0xff, 0x87, 0x8b, 0xff, 0xff, 0x8c, 0xff, 0xff };
            mockLayoutVersion = 0;
            ToolLayoutUpdate();
            CHECK(!mockLayoutSize && mockLayoutVersion == 212, "Leisten: Eintrag erfunden");
            mockLayoutVersion = 0;
            InitFileWriteData("", "", old, sizeof old);
            ToolLayoutUpdate(); ToolLayoutUpdate();
            CHECK(mockLayoutSize == sizeof neu && !memcmp(mockLayout, neu, sizeof neu), "Leisten: Eintrag %d Byte", mockLayoutSize);
            mockLayoutSize = 0;
        }
    }

    /* ---- 25. Werkzeug-Kopien freischalten + synchron halten ----
     * (22.12.2026, Johannes: Die ganze Noten-Werkzeug-Gruppe war
     * inaktiv/grau, auch im schwebenden Kasten. Ursache: Die
     * Vorlagen hatten ~GS_ENABLED wie in IconEd, aber niemand
     * schaltete die Kopien frei. Jetzt sind die Vorlagen nur
     * ~GS_USABLE, die Steuerungen stehen in der NEnableList und
     * MSG_GEN_CONTROL_TWEAK_DUPLICATED_TOOLBOX_UI schaltet jede
     * sichtbare Kopie frei und setzt Notenwert/Punkt/Werkzeug
     * auf den wirklichen Stand. Im Host zaehlbar: die Zahl der
     * Nachrichten an die Kopien je Gruppe. Ausgeblendete
     * Werkzeuge duerfen keine bekommen (die Bibliothek loescht
     * sie gleich danach).
     * Gruppe 0 alle: 2x freischalten + 2x Auswahl = 4.
     * Gruppe 0 nur Notenwert: 1 + 1 = 2.
     * Gruppe 1 alle: 5x freischalten, keine Auswahl = 5.
     * Gruppe 2 / 3: je 1x freischalten + 1x Auswahl = 2.
     * Gruppe 4 nur Abspielen: 1.
     * Keins sichtbar / kein Block: 0. */
    {
        mockSelf.NNCI_group = 0;
        mockNoopCount = 0;
        NNoteControlClass_MSG_GEN_CONTROL_TWEAK_DUPLICATED_TOOLBOX_UI(
            1, 0x7);
        CHECK(mockNoopCount == 6,
              "Werkzeuge: Aufbau Notenwerte alle = %d statt 6",
              mockNoopCount);
        mockNoopCount = 0;
        NNoteControlClass_MSG_GEN_CONTROL_TWEAK_DUPLICATED_TOOLBOX_UI(
            1, NFEAT_DUR);
        CHECK(mockNoopCount == 2,
              "Werkzeuge: Aufbau nur Notenwert = %d statt 2 "
              "(ausgeblendete angesprochen?)", mockNoopCount);
        mockSelf.NNCI_group = 1;
        mockNoopCount = 0;
        NNoteControlClass_MSG_GEN_CONTROL_TWEAK_DUPLICATED_TOOLBOX_UI(
            1, 0x1f);
        CHECK(mockNoopCount == 5,
              "Werkzeuge: Aufbau Zeichen alle = %d statt 5",
              mockNoopCount);
        mockSelf.NNCI_group = 2;
        mockNoopCount = 0;
        NNoteControlClass_MSG_GEN_CONTROL_TWEAK_DUPLICATED_TOOLBOX_UI(
            1, NFEAT_PLAY);
        CHECK(mockNoopCount == 1,
              "Werkzeuge: Aufbau nur Abspielen = %d statt 1",
              mockNoopCount);
        mockNoopCount = 0;
        NNoteControlClass_MSG_GEN_CONTROL_TWEAK_DUPLICATED_TOOLBOX_UI(
            1, 0);
        NNoteControlClass_MSG_GEN_CONTROL_TWEAK_DUPLICATED_TOOLBOX_UI(
            0, 0x3);
        CHECK(mockNoopCount == 0,
              "Werkzeuge: Aufbau ohne Werkzeuge/Block = %d statt 0",
              mockNoopCount);
        mockSelf.NNCI_group = 0;
        printf("   Werkzeuge: Kopien freischalten/Auswahl je "
               "Gruppe 6/2/5/2/2/1/0 Nachrichten wie erwartet\n");
    }

    /* ---- 26. Triolen (2.1) ---- */
    {
        char a[4000], b[4000];
        Boolean full;
        word n, r;

        newScore(PR_TREBLE, 0, 4, 4, 0, "Triolen", "");
        type("8rcde|efg|r4a8gf|r4gab|6cdefgar4c");
        /* r mitten drin schaltet um: 6 Achteltriolen, dann gerade */
        CHECK(g_staffEventCount[0] == 19, "Triolen: %d Ereignisse statt 19", g_staffEventCount[0]);
        CHECK(E(0, 0)->NE_flags == EF_TRI && E(0, 5)->NE_flags == EF_TRI && E(0, 6)->NE_flags == 0, "Triolen: Merkmale falsch");
        CHECK(EventOnset(0, 1) == 16 && EventOnset(0, 3) == 48 && EventOnset(0, 6) == 96 && EventOnset(0, 9) == 192,
              "Triolen: Einsatzzeiten %ld %ld %ld %ld", (long) EventOnset(0, 1), (long) EventOnset(0, 3),
              (long) EventOnset(0, 6), (long) EventOnset(0, 9));
        /* r4gab: Vierteltriole = Halbe */
        CHECK(EventOnset(0, 12) == 192 + 96, "Vierteltriole endet bei %ld", (long) EventOnset(0, 12));
        n = TripletGroupLength(E(0, 9), 3, FALSE, &full);
        CHECK(n == 3 && full, "Vierteltriole: Gruppe %d, voll %d", n, full);
        type("r8dr");                       /* unvollstaendig: rote 3 */
        g_inputTriplet = 0;
        snap("26-triolen", 0, 2.0, TRUE);

        /* Achtel + zwei Sechzehntel + Achtel ist EINE Triole */
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("r8c6de8f");
        n = TripletGroupLength(E(0, 0), 4, FALSE, &full);
        CHECK(n == 4 && full, "Gemischte Triole: Gruppe %d, voll %d", n, full);
        g_inputTriplet = 0;

        /* markieren und R: drei Achtel werden zur Triole und zurueck */
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("8cdefg");
        ctl(VC_HOME, 0); ctl(VC_RIGHT, 0); ctl(VC_RIGHT, 1);
        CHECK(g_selectedEvent == 1, "Triole: markiert %d", g_selectedEvent);
        n = g_undoCount;
        key('r');
        CHECK(!g_inputTriplet && !(E(0, 0)->NE_flags & EF_TRI) && (E(0, 1)->NE_flags & EF_TRI) && (E(0, 3)->NE_flags & EF_TRI) &&
              !(E(0, 4)->NE_flags & EF_TRI), "Triole auf Markierung falsch");
        CHECK(g_undoCount == n + 1, "Triole: %d Undo-Schritte", g_undoCount - n);
        key('r');
        CHECK(!(E(0, 1)->NE_flags & EF_TRI) && !(E(0, 3)->NE_flags & EF_TRI), "Triole zuruecknehmen falsch");
        NProcessClass_MSG_NC_UNDO();
        CHECK(E(0, 2)->NE_flags & EF_TRI, "Triole: Rueckgaengig falsch");
        /* letzte Note allein ergibt keine Triole: nichts aendert sich */
        g_selectedEvent = 4;
        key('r');
        CHECK(!(E(0, 4)->NE_flags & EF_TRI), "Triole aus einer Note");
        g_selectedEvent = 0xffff;

        /* Datei und MIDI: Klavier, Triolen gegen Achtel, Pausen, Bogen,
         * Vierteltriolen; einmal mit Viertel-, einmal mit Achtel-Auftakt */
        for (r = 0; r < 3; r++) {
            newScore(PR_PIANO, 1, 4, 4, (byte) r, "Triolen und MIDI", "Test");
            if (r == 1) type("8d"); else if (r == 2) type("4d");
            type("r8gahgfer4g8ga|r4gahr2c|r8c d6cdefgar8dcr4g8ar|1g");
            g_inputTriplet = 0;
            type(">"); ctl(VC_HOME, 0);
            if (r == 1) type("8 "); else if (r == 2) type("4 ");
            type("8c_dcdcdcd|2g.r8dedr|4cdr8dcdr4c|r8cdetr4e2g");
            g_inputTriplet = 0;
            DumpScore(a, sizeof a);
            if (r == 2) snap("26-triolen-klavier", 0, 2.0, TRUE);
            fh = FileCreate("TRIOLE.MID", 0, 0);
            NContentClass_MSG_NC_WRITE_MIDI(fh);
            FileClose(fh, 0);
            fh = FileCreate("TRIOLE.NOT", 0, 0);
            NContentClass_MSG_NC_WRITE_FILE(fh);
            FileClose(fh, 0);
            newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
            fh = FileOpen("TRIOLE.NOT", 0);
            NContentClass_MSG_NC_READ_FILE(fh);
            FileClose(fh, 0);
            DumpScore(b, sizeof b);
            CHECK(!strcmp(a, b), "Triolen: Speichern/Laden ungleich\n%s\n%s", a, b);
            CHECK(ImportMid("TRIOLE.MID") == 0, "Triolen: MIDI-Import");
            DumpScore(b, sizeof b);
            CHECK(!strcmp(a, b), "MIDI ungleich");
            if (strcmp(a, b)) printf("   Auftakt %d, MIDI hin und zurueck:\n  vor:%s\n  nach:%s\n", r, a, b);
            snap(r == 2 ? "26-triolen-midi" : "26-x", 0, 2.0, TRUE);
        }

        /* gerade Noten bleiben beim Import gerade (alle Beispiele) */
        for (r = 0; r < 2; r++) {
            word tri = 0;
            CHECK(!(ImportMid(r ? "MENUETT.MID" : "MENUALT.MID") & 0xff), "Import Menuett");
            for (e = 0; e < g_scoreHeader.SH_staffCount; e++) for (n = 0; n < g_staffEventCount[e]; n++) if (E(e, n)->NE_flags & EF_TRI) tri++;
            CHECK(!tri, "Menuett: %d falsche Triolen", tri);
        }

        /* mit Liedtext: Zahl immer oben */
        newScore(PR_TREBLE, -1, 3, 4, 0, "", "");
        type("r8agfr4ag|r8cdcr4ha|r4e8dr4ch");
        g_inputTriplet = 0;
        LyricsSet(0, "Al-le mei-ne Ent-chen schwim-men auf dem See", 44);
        Changed(TRUE);
        snap("26-triolen-text", 0, 2.0, TRUE);
    }

    /* ---- 27. Transponieren (2.1) ---- */
    {
        char a[4000], b[4000];
        sword st, se;
        sbyte k;
        int iv, dn, key0, bad = 0;
        word i;

        /* alle Intervalle, beide Richtungen, alle Tonarten: jeder Ton muss
         * genau um die Halbtoene wandern, leitereigene Toene leitereigen
         * bleiben, und die neue Tonart hat hoechstens 6 Vorzeichen */
        for (key0 = -7; key0 <= 7; key0++) for (iv = 0; iv < NTI; iv++) for (dn = 0; dn < 2; dn++) {
            newScore(PR_TREBLE, (sbyte) key0, 4, 4, 0, "", "");
            type("4cdefgahc#d-e#");
            for (i = 0; i < g_staffEventCount[0]; i++) a[i] = StepMidi(E(0, i)->NE_step[0], E(0, i)->NE_alter[0]);
            if (!Transpose((byte) iv, (Boolean) dn, TW_SCORE)) { bad++; continue; }
            TransPlan((byte) iv, (Boolean) dn, (sbyte) key0, TRUE, &st, &se);
            if (g_scoreHeader.SH_key > 6 || g_scoreHeader.SH_key < -6) if (iv != TI_OCT) bad++;
            for (i = 0; i < g_staffEventCount[0]; i++) {
                if (StepMidi(E(0, i)->NE_step[0], E(0, i)->NE_alter[0]) != a[i] + se) bad++;
                if (i < 7 && E(0, i)->NE_alter[0] != KeyAlter(StepDegree(E(0, i)->NE_step[0]), g_scoreHeader.SH_key)) bad++;
            }
        }
        CHECK(!bad, "Transponieren: %d Fehler in 360 Faellen", bad);

        /* F-Dur eine grosse Sekunde hoeher = G-Dur, zurueck gleich */
        newScore(PR_PIANO, -1, 4, 4, 0, "Transponieren", "");
        type("4fagb|2cC^F>4f_AC2b|1f");
        DumpScore(a, sizeof a);
        snap("27-vorher", 0, 2.0, TRUE);
        i = g_undoCount;
        CHECK(Transpose(TI_MAJ2, FALSE, TW_SCORE) && g_scoreHeader.SH_key == 1, "F nach G: Tonart %d", g_scoreHeader.SH_key);
        CHECK(g_undoCount == i + 1, "Transponieren: %d Undo-Schritte", g_undoCount - i);
        snap("27-nachher", 0, 2.0, TRUE);
        CHECK(Transpose(TI_MAJ2, TRUE, TW_SCORE), "G nach F");
        DumpScore(b, sizeof b);
        CHECK(!strcmp(a, b), "Transponieren hin und zurueck ungleich\n%s\n%s", a, b);
        /* nur eine Zeile: Tonart und andere Zeile bleiben */
        k = E(0, 0)->NE_step[0];
        g_curPart = 1; g_curPos = 0;
        i = (word) (E(1, 0)->NE_step[0] + 7);
        CHECK(Transpose(TI_OCT, FALSE, TW_STAFF) && g_scoreHeader.SH_key == -1 && E(0, 0)->NE_step[0] == k &&
              E(1, 0)->NE_step[0] == (sbyte) i, "nur eine Notenzeile falsch");
        /* Tonumfang: nichts aendern, kein Undo-Schritt */
        for (i = 0; i < 12 && Transpose(TI_OCT, FALSE, TW_SCORE); i++) ;
        CHECK(i < 12, "Tonumfang nicht geprueft");
        DumpScore(a, sizeof a);
        k = (sbyte) g_undoCount;
        CHECK(!Transpose(TI_OCT, FALSE, TW_SCORE), "zu hoch nicht gemeldet");
        DumpScore(b, sizeof b);
        CHECK(!strcmp(a, b) && k == (sbyte) g_undoCount, "zu hoch: Partitur doch geaendert");
        printf("   Transponieren: 360 Faelle geprueft, %d falsch\n", bad);
    }

    /* ---- mehrere Noten markieren (2.6) ---- */
    {
        static char a[20000], b[20000];
        word first, n, i, undo;
        Mark m;

        newScore(PR_PIANO, 1, 4, 4, 0, "Markieren", "");
        type("4gahc|dcha|2g4pg");
        g_curPart = 0;
        ctl(VC_HOME, 0);
        CHECK(!SelectionGet(&first), "am Anfang schon markiert");
        ctl(VC_RIGHT, 0);
        for (i = 0; i < 3; i++) ctl(VC_RIGHT, 1);
        n = SelectionGet(&first);
        CHECK(n == 3 && first == 1 && g_curPos == 4, "Umschalt+rechts: %d ab %d", n, first);
        ctl(VC_LEFT, 1);
        CHECK(SelectionGet(&first) == 2 && first == 1, "Umschalt+links verkleinert nicht");
        for (i = 0; i < 2; i++) ctl(VC_LEFT, 1);
        CHECK(SelectionGet(&first) == 2 && first == 0, "Umschalt+links ueber den Anker: %d ab %d", SelectionGet(&first), first);
        ctl(VC_RIGHT, 0);
        CHECK(!SelectionGet(&first) && g_curPos == 2, "Pfeil hebt nicht auf");
        ctl(VC_END, 1);
        CHECK(SelectionGet(&first) == 9 && first == 2, "Umschalt+Ende: %d ab %d", SelectionGet(&first), first);
        ctl(VC_LEFT, 0);
        CHECK(!SelectionGet(&first) && g_curPos == 2, "Pfeil links: Anfang");
        ctl(VC_HOME, 1);
        CHECK(SelectionGet(&first) == 2 && first == 0, "Umschalt+Pos1");

        /* so meldet GEOS unter Basebox Umschalt+Pfeil: Ziffernblock */
        ctl(VC_END, 0);
        NContentClass_MSG_META_KBD_CHAR((CS_CONTROL << 8) | VC_LSHIFT, CF_FIRST_PRESS | CF_STATE_KEY | (SS_LSHIFT << 8), 0);
        ctl('4', 0); ctl('4', 0);
        CHECK(SelectionGet(&first) == 2 && first == 9, "Umschalt+Pfeil als Ziffer");
        ctl('7', 0);
        CHECK(SelectionGet(&first) == 11, "Umschalt+Pos1 als Ziffer");
        NContentClass_MSG_META_KBD_CHAR((CS_CONTROL << 8) | VC_LSHIFT, CF_RELEASE | CF_STATE_KEY, 0);
        ctl('6', 0);
        CHECK(SelectionGet(&first) == 11, "Ziffernblock ohne Umschalt");
        SelectNone(); g_curPos = 0; SelectTo(1);

        /* Pfeil hoch, zurueck; Kreuz; ein Rueckgaengig-Schritt */
        DumpScore(a, sizeof a);
        undo = g_undoCount;
        ctl(VC_UP, 0);
        CHECK(E(0, 0)->NE_step[0] == 5 && E(0, 1)->NE_step[0] == 6 && E(0, 2)->NE_step[0] == 6 && SelectionGet(&first) == 2, "Pfeil hoch");
        CHECK(g_undoCount == undo + 1, "Pfeil hoch: Undo-Schritte");
        ctl(VC_DOWN, 0);
        DumpScore(b, sizeof b);
        CHECK(!strcmp(a, b), "hoch und runter ungleich");
        key('#');
        CHECK(E(0, 0)->NE_alter[0] == 1 && E(0, 1)->NE_alter[0] == 1 && !E(0, 2)->NE_alter[0], "Kreuz");
        key('=');
        CHECK(!E(0, 0)->NE_alter[0] && !E(0, 1)->NE_alter[0], "Aufloesung");
        key('8');
        CHECK(E(0, 0)->NE_duration == DU_8 && E(0, 1)->NE_duration == DU_8 && E(0, 2)->NE_duration == DU_4, "Notenwert");
        key('4'); key('.');
        CHECK((E(0, 0)->NE_flags & EF_DOT) && (E(0, 1)->NE_flags & EF_DOT) && !(E(0, 2)->NE_flags & EF_DOT), "Punkt");
        key('.');
        CHECK(!(E(0, 0)->NE_flags & EF_DOT) && !(E(0, 1)->NE_flags & EF_DOT), "Punkt weg");
        for (i = 0; i < 9; i++) ctl(VC_UP, 1);
        CHECK(E(0, 0)->NE_step[0] <= ST_MAX && E(0, 1)->NE_step[0] == E(0, 0)->NE_step[0] + 1, "Tonumfang");
        while (E(0, 0)->NE_step[0] > 4) ctl(VC_DOWN, 1);
        DumpScore(b, sizeof b);
        CHECK(!strcmp(a, b), "nach allem ungleich\n%s\n%s", a, b);

        /* Kopieren, zweimal einfuegen, mit Akkord und Bogen */
        memset(&m, 0, sizeof m); strcpy(m.MK_chord, "Am7"); m.MK_bar = MB_START;
        MarkPut(0, 1, &m);
        CHECK(SlurRange(0, 0, 1) == SLT_CLOSED, "Bogen aus Markierung");
        Changed(TRUE);
        ClipCopy(FALSE);
        n = g_staffEventCount[0];
        ClipPaste();
        CHECK(g_staffEventCount[0] == n + 2 && g_curPos == 4 && !SelectionGet(&first), "Einfuegen: %d", g_staffEventCount[0]);
        ClipPaste();
        CHECK(g_staffEventCount[0] == n + 4 && g_curPos == 6, "zweimal einfuegen");
        for (i = 0; i < 6; i++) CHECK(E(0, i)->NE_step[0] == 4 + (sword) (i & 1), "eingefuegte Note %d", i);
        MarkGet(0, 5, &m);
        CHECK(!strcmp(m.MK_chord, "Am7") && !m.MK_bar, "Akkord kopiert, Wiederholung nicht: %s %d", m.MK_chord, m.MK_bar);
        LockAll();
        CHECK(SlurEnd(0, 2) == 3 && SlurEnd(0, 4) == 5, "Boegen der Kopien");
        UnlockAll();
        /* halber Bogen kopiert: Rest faellt weg */
        SelectNote(0); ClipCopy(FALSE); g_curPos = 11; SelectNone(); ClipPaste();
        MarkGet(0, 11, &m);
        CHECK(!m.MK_expr, "halber Bogen blieb: %x", m.MK_expr);
        NProcessClass_MSG_NC_UNDO(); NProcessClass_MSG_NC_UNDO(); NProcessClass_MSG_NC_UNDO();
        CHECK(g_staffEventCount[0] == n, "Rueckgaengig: %d statt %d", g_staffEventCount[0], n);

        /* in die andere Zeile verschieben: ausschneiden, einfuegen */
        SelectNone(); g_curPos = 0;
        ctl(VC_RIGHT, 1); ctl(VC_RIGHT, 1);
        ClipCopy(TRUE);
        CHECK(g_staffEventCount[0] == n - 2 && g_curPos == 0, "Ausschneiden");
        MarkGet(0, 0, &m);
        CHECK(m.MK_bar == MB_START, "Wiederholung beim Loeschen verloren");
        ctl(VC_NEXT, 0);
        ClipPaste();
        CHECK(g_staffEventCount[1] == 2 && E(1, 1)->NE_step[0] == 5, "in andere Zeile eingefuegt");

        /* Haltebogen nur zwischen gleichen Toenen */
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("4ccde|eepp");
        ctl(VC_HOME, 1);
        key('t');
        CHECK((E(0, 0)->NE_flags & EF_TIE) && !(E(0, 1)->NE_flags & EF_TIE) && !(E(0, 2)->NE_flags & EF_TIE) &&
              (E(0, 3)->NE_flags & EF_TIE) && (E(0, 4)->NE_flags & EF_TIE) && !(E(0, 5)->NE_flags & EF_TIE), "Haltebogen bei Markierung");
        key('t');
        for (i = 0; i < 8; i++) CHECK(!(E(0, i)->NE_flags & EF_TIE), "Haltebogen weg %d", i);

        /* zwei Triolen auf einmal, wieder weg */
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("8cdefgahc");
        ctl(VC_HOME, 0);
        for (i = 0; i < 6; i++) ctl(VC_RIGHT, 1);
        key('r');
        for (i = 0; i < 8; i++) CHECK(!(E(0, i)->NE_flags & EF_TRI) == (i >= 6), "Triole %d", i);
        key('r');
        for (i = 0; i < 8; i++) CHECK(!(E(0, i)->NE_flags & EF_TRI), "Triole weg %d", i);
        /* nur Markiertes transponieren */
        SelectNote(1); SelectTo(2);
        CHECK(Transpose(TI_OCT, FALSE, TW_SELECTION) && !E(0, 0)->NE_step[0] && E(0, 1)->NE_step[0] == 8 &&
              E(0, 2)->NE_step[0] == 9 && E(0, 3)->NE_step[0] == 3, "Markiertes transponieren");
        snap("28-markiert", 0, 2.0, TRUE);

        /* Bogen-Umbau: Ueberschneidungen ergeben immer ganze Boegen */
        srand(7);
        for (i = 0; i < 400; i++) {
            word x = rand() % 8, y = rand() % 8, k, open = 0;
            if (x == y) continue;
            if (x > y) { word z = x; x = y; y = z; }
            n = SlurRange(0, x, y);
            for (k = 0; k < 8; k++) {
                MarkGet(0, k, &m);
                if (m.MK_expr & MX_SLUREND) { CHECK(open, "Bogenende ohne Anfang (%d..%d)", x, y); open = 0; }
                if (m.MK_expr & MX_SLUR) { CHECK(!open, "Bogen im Bogen (%d..%d)", x, y); open = 1; }
            }
            CHECK(!open, "Bogen ohne Ende (%d..%d)", x, y);
            LockAll();
            CHECK((n == SLT_REMOVED) == !((ExprOf(0, x) & MX_SLUR) && SlurEnd(0, x) == y), "Bogen %d..%d", x, y);
            UnlockAll();
        }

        /* Zufall: markieren, kopieren, einfuegen, loeschen; jeder Schritt
         * laesst sich zuruecknehmen. Bloecke wandern dabei. */
        mockMove = 1;
        for (i = 0; i < 600; i++) {
            word u, c0 = g_staffEventCount[0];
            DumpScore(a, sizeof a);
            if (g_staffEventCount[0]) { SelectNote(rand() % g_staffEventCount[0]); SelectTo(rand() % g_staffEventCount[0]); }
            n = SelectionGet(&first);
            UndoClear();
            switch (rand() % 7) {
            case 0: ClipCopy(FALSE); ClipPaste(); if (g_staffEventCount[0] != c0 + n) CHECK(0, "Einfuegen %d", i); break;
            case 1: ClipCopy(TRUE); if (g_staffEventCount[0] != c0 - n) CHECK(0, "Ausschneiden %d", i); break;
            case 2: ClipPaste(); break;
            case 3: ctl(VC_UP, 0); break;
            case 4: key('r'); break;
            case 5: if (n) SlurRange(0, first, first + n - 1); Changed(TRUE); break;
            case 6: UndoPush(); ChangePut(1 + rand() % 14, rand() % 15 - 7, 1 + rand() % 12, 2 << (rand() % 3)); Changed(TRUE); break;
            }
            u = g_undoCount;
            if (u > 1) CHECK(0, "%d Undo-Schritte", u);
            if (u) { NProcessClass_MSG_NC_UNDO(); DumpScore(b, sizeof b); if (strcmp(a, b)) CHECK(0, "Undo %d", i); NProcessClass_MSG_NC_REDO(); }
            if (g_staffEventCount[0] > 60) { SelectNote(0); SelectTo(40); DeleteSelection(); }
            if (!g_staffEventCount[0]) type("8cde4fg");
        }
        mockMove = 0;

        /* volle Zeile: nichts passiert */
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("4cdef");
        while (g_staffEventCount[0] * 2 <= MAX_STAFF_EVENTS) { SelectNote(0); SelectTo(g_staffEventCount[0] - 1); ClipCopy(FALSE); ClipPaste(); }
        n = g_staffEventCount[0];
        SelectNote(0); SelectTo(n - 1); ClipCopy(FALSE); ClipPaste();
        CHECK(g_staffEventCount[0] == n, "ueber 1500 Noten eingefuegt");
        SelectNote(0); SelectTo(n - 1); ctl(VC_DEL, 0);
        CHECK(!g_staffEventCount[0] && !g_curPos, "alles loeschen");
        printf("   Markieren: geprueft\n");
    }

    /* ---- 29. Zwei Stimmen in einer Zeile (2.7) ---- */
    {
        static char a[20000], b[20000];
        word i, r, n, undo;
        HitInfo h;
        FileHandle fh;
        Mark m;
        long c0;

        /* Eingabe: Takt der ersten, Z, Takt der zweiten */
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("4c^def|gagf");
        CHECK(g_curPart == 0, "Stimme 1");
        key('z');
        CHECK(g_curPart == 4 && g_curPos == 0 && VoiceCursorTime() == 192, "Z: Anfang des letzten Takts, %ld", (long) VoiceCursorTime());
        undo = g_undoCount;
        type("e");
        CHECK(g_staffEventCount[4] == 2 && (E(4, 0)->NE_flags & EF_HIDDEN) && E(4, 0)->NE_duration == DU_1 && E(4, 1)->NE_duration == DU_4, "Pause davor: %d", g_staffEventCount[4]);
        CHECK(E(4, 1)->NE_step[0] < E(0, 4)->NE_step[0], "zweite Stimme nicht unter der ersten");
        CHECK(g_undoCount == undo + 1, "Undo-Schritte");
        NProcessClass_MSG_NC_UNDO();
        CHECK(!g_staffEventCount[4], "Undo: %d", g_staffEventCount[4]);
        NProcessClass_MSG_NC_REDO();
        CHECK(g_staffEventCount[4] == 2 && g_curPart == 4, "Redo");
        type("fed");
        LockAll();
        CHECK(!VoiceStem(0, 0) && VoiceStem(0, 192) == 1 && VoiceStem(4, 200) == -1, "Halsrichtung");
        UnlockAll();
        key('z');
        CHECK(g_curPart == 0 && g_curPos == 8, "Z zurueck: %d", g_curPos);
        ctl(VC_NEXT, 0);
        CHECK(g_curPart == 4 && g_curPos == 5, "Bild runter in die zweite: %d %d", g_curPart, g_curPos);
        ctl(VC_NEXT, 0);
        CHECK(g_curPart == 4, "unter der letzten");
        ctl(VC_PREVIOUS, 0);
        CHECK(g_curPart == 0, "Bild hoch");
        /* Pfeile am Ende der leeren zweiten Stimme */
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("4c^def"); ctl(VC_HOME, 0); key('z');
        CHECK(VoiceCursorTime() == 0, "Anfang");
        ctl(VC_RIGHT, 0); ctl(VC_RIGHT, 0);
        CHECK(VoiceCursorTime() == 96, "Pfeil rechts: %ld", (long) VoiceCursorTime());
        ctl(VC_LEFT, 0);
        CHECK(VoiceCursorTime() == 48, "Pfeil links");
        type("8ga");
        CHECK(g_staffEventCount[4] == 3 && E(4, 0)->NE_duration == DU_4 && (E(4, 0)->NE_flags & EF_HIDDEN), "ab der zweiten Note");
        type(" ");
        CHECK(!(E(4, 3)->NE_flags & EF_HIDDEN), "eingegebene Pause ist sichtbar");
        key('u');
        CHECK(E(4, 3)->NE_flags & EF_HIDDEN, "U");
        key('u');
        CHECK(!(E(4, 3)->NE_flags & EF_HIDDEN), "U zurueck");
        ctl(VC_LEFT, 0); key('u');
        CHECK(!(E(4, 2)->NE_flags & EF_HIDDEN), "U auf Note");

        /* Vorzeichen gelten fuer beide Stimmen */
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("2c^#e"); key('z'); type("2ac#");
        while (E(4, 1)->NE_step[0] < E(0, 0)->NE_step[0]) { SelectNote(1); ctl(VC_UP, 1); }
        LockAll();
        (void) VoiceAccidentals(4, 1);
        CHECK(!AccidentalShow(E(0, 0)->NE_step[0], 1, FALSE), "Kreuz der ersten gilt nicht in der zweiten");
AccidentalReset(0);
        (void) VoiceAccidentals(4, 0);
        CHECK(AccidentalShow(E(0, 0)->NE_step[0], 0, FALSE), "gleichzeitig: Kreuz der ersten nicht gemerkt");
        UnlockAll();

        /* Versatz: Sekunde ja, Terz nein, Einklang nein, Einklang Halbe/Viertel ja */
        {
            static const struct { const char *s1, *s2; Boolean sh; } t[] = {
                { "4g", "4f", 1 }, { "4g", "4e", 0 }, { "4g", "4g", 0 }, { "4g", "2g", 1 }, { "4g", "8g", 0 },
                { "2g", "1g", 1 }, { "4g", "4a", 1 }, { "4g", "4g#", 1 }, { "4g", "4 ", 0 } };
            for (i = 0; i < sizeof t / sizeof *t; i++) {
                newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
                type(t[i].s1); key('z'); type(t[i].s2);
                if (E(4, 0)->NE_count) { E(4, 0)->NE_step[0] += (E(0, 0)->NE_step[0] - E(4, 0)->NE_step[0] + 3) / 7 * 7; }
                LockAll();
                CHECK(VoiceShifted(4, 0) == t[i].sh, "Versatz %s/%s (%d %d)", t[i].s1, t[i].s2, E(0,0)->NE_step[0], E(4,0)->NE_step[0]);
                UnlockAll();
            }
        }

        /* Sonderfaelle im Bild: Sekunden, Vorzeichen, Punkte, Pausen, Triolen,
         * Einklang, ganze Noten, unsichtbare Pausen, Haltebogen */
        newScore(PR_TREBLE, 0, 4, 4, 0, "Sonderfaelle", "");
        type("4h#h-4h.8a|4 agg#|1a|4c8d d4ct4c|r8cder2c4 |4cahg#|2g#a");
        g_inputTriplet = 0;
        ctl(VC_HOME, 0); key('z');
        type("4g#g4a.8a|4 a#fg|2g2h|4 8 f4gt4g|r8feft4f2 |");
        g_inputTriplet = 0; key('u');
        type("4  ge|2f#a");
        for (i = 0; i < g_staffEventCount[4]; i++) if (E(4, i)->NE_count) while (E(4, i)->NE_step[0] < 2) E(4, i)->NE_step[0] += 7;
        SlurRange(4, 0, 2); SlurRange(0, 0, 2);
        memset(&m, 0, sizeof m); m.MK_expr = MX_FERMATA; MarkPut(4, g_staffEventCount[4] - 1, &m); MarkPut(0, g_staffEventCount[0] - 1, &m);
        Changed(TRUE);
        snap("29-sonder", 0, 3.0, TRUE);
        snap("29-sonder-druck", 0, 3.0, FALSE);

        /* Choralanfang in zwei Zeilen: Sopran/Alt, Tenor/Bass */
        for (r = 0; r < 2; r++) {
            newScore(PR_PIANO, -1, 4, 4, 2, "Nun danket alle Gott", "Johann Cr\237ger, 1647");
            type("4c^|ccdd|2c.4a|bagf|2g4f ");
            ctl(VC_HOME, 0); key('z');
            type("4f|ffff|8fefg4f8fe|4dfed|4fef ");
            g_curPart = 1; g_curPos = 0; SelectNone();
            type("4a|aabb|2a.4c|8bh4cca|2c4a ");
            for (i = 0; i < g_staffEventCount[1]; i++) while (E(1, i)->NE_step[0] < -3) E(1, i)->NE_step[0] += 7;
            Changed(TRUE);
            ctl(VC_HOME, 0); key('z');
            type("4f|fdbb|2f.4f|gacd|2c4f ");
            for (i = 0; i < g_staffEventCount[5]; i++) while (E(5, i)->NE_count && E(5, i)->NE_step[0] > -5) E(5, i)->NE_step[0] -= 7;
            LyricsSet(0, "Nun dan-ket al-le Gott mit Her-zen, Mund und H\212n-den", strlen("Nun dan-ket al-le Gott mit Her-zen, Mund und H.n-den"));
            if (r) {                    /* mit Zeichen in beiden Stimmen */
                SlurRange(0, 1, 3); SlurRange(4, 5, 7);
                memset(&m, 0, sizeof m); m.MK_expr = MX_FERMATA; MarkPut(0, 5, &m); MarkPut(5, 5, &m);
                strcpy(m.MK_chord, "F"); m.MK_expr = 0; MarkPut(4, 0, &m);
            }
            Changed(TRUE);
            CHECK(g_staffEventCount[4] && EventOnset(4, g_staffEventCount[4]) == EventOnset(0, g_staffEventCount[0]) &&
                  EventOnset(5, g_staffEventCount[5]) == EventOnset(1, g_staffEventCount[1]), "Choral: Laengen");
            snap(r ? "29-choral-zeichen" : "29-choral", 0, 3.0, FALSE);
            snap("29-choral-schirm", 0, 2.0, TRUE);
            DumpScore(a, sizeof a);
            fh = FileCreate("STIMMEN.MID", 0, 0); NContentClass_MSG_NC_WRITE_MIDI(fh); FileClose(fh, 0);
            fh = FileCreate("STIMMEN.NOT", 0, 0); NContentClass_MSG_NC_WRITE_FILE(fh); FileClose(fh, 0);
            /* Schnappschuss */
            type("c"); NProcessClass_MSG_NC_UNDO();
            DumpScore(b, sizeof b);
            CHECK(!strcmp(a, b), "Schnappschuss ungleich\n%s\n%s", a, b);
            n = g_markCount;
            newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
            CHECK(!g_staffEventCount[4], "neu: zweite Stimme nicht leer");
            fh = FileOpen("STIMMEN.NOT", 0); NContentClass_MSG_NC_READ_FILE(fh); FileClose(fh, 0);
            DumpScore(b, sizeof b);
            CHECK(!strcmp(a, b), "Speichern/Laden ungleich\n%s\n%s", a, b);
            CHECK(g_markCount == n, "Zeichen nach dem Laden: %d statt %d", g_markCount, n);
            if (r) { MarkGet(5, 5, &m); CHECK(m.MK_expr & MX_FERMATA, "Fermate der zweiten Stimme verloren"); }
            CHECK(!ImportMid("STIMMEN.MID"), "Import");
            DumpScore(b, sizeof b);
            CHECK(!strcmp(a, b), "MIDI ungleich\n%s\n%s", a, b);
            if (r) { MarkGet(5, 5, &m); CHECK(m.MK_expr & MX_FERMATA, "MIDI: Fermate verloren"); }
        }
        /* Transponieren nimmt alle Stimmen mit */
        CHECK(Transpose(TI_MAJ2, FALSE, TW_SCORE) && Transpose(TI_MAJ2, TRUE, TW_SCORE), "Transponieren");
        DumpScore(b, sizeof b);
        CHECK(!strcmp(a, b), "Transponieren hin und zurueck\n%s\n%s", a, b);

        /* Wiedergabe: vier Toene zugleich */
        c0 = capN; StartPlay(TRUE);
        { int mx = 0; for (i = 0; i < 200 && g_playing; i++) { run(1); if (fmNotes > mx) mx = fmNotes; } }
        LockAll(); UnlockAll();
        StopPlay();

        /* Mausklick: jede Note jeder Stimme laesst sich treffen */
        g_mouseMode = MM_POINTER; n = 0;
        for (r = 0; r < MAX_PARTS; r++) for (i = 0; i < g_staffEventCount[r]; i++) {
            sword x, y, bot; word si, k;
            if (E(r, i)->NE_flags & EF_REST) continue;
            LockAll();
            si = SystemAt(ONSET(r, i)); k = g_layoutSystems[si].SY_page;
            x = ColumnX(si, ONSET(r, i)) + (VoiceShifted(r, i) ? g_staffLineSpacing * 6 / 5 : 0);
            bot = g_clefBottomStep[g_scoreHeader.SH_clef[PART_STAFF(r)]];
            y = g_layoutSystems[si].SY_staffY[PART_STAFF(r)] + g_staffLineSpacing * 4 - (E(r, i)->NE_step[0] - bot) * g_staffLineSpacing / 2;
            UnlockAll();
            if (!HitTest(PageLeft(k) + x / UNITS_PER_POINT, PageTop(k) + y / UNITS_PER_POINT, &h) || h.eventIndex != i || h.part != r) {
                /* Einklang: beide Stimmen richtig */
                if (h.eventIndex == 0xffff || E(h.part, h.eventIndex)->NE_step[0] != E(r, i)->NE_step[0]) { n++; printf("   verfehlt: %d/%d -> %d/%d\n", r, i, h.part, h.eventIndex); }
            }
        }
        CHECK(!n, "%d Noten nicht getroffen", n);

        /* Zufall in beiden Stimmen, Bloecke wandern; Undo/Redo, MIDI egal */
        mockMove = 1;
        newScore(PR_PIANO, 2, 3, 4, 0, "", "");
        for (i = 0; i < 1500; i++) {
            static const char ks[] = "cdefgahbCEG 1248.#-rtuzzszsu";
            DumpScore(a, sizeof a);
            UndoClear();
            r = rand() % 40;
            if (r < 28) key(ks[r]);
            else if (r < 30) ctl(VC_NEXT, 0);
            else if (r < 32) ctl(VC_PREVIOUS, 0);
            else if (r < 33) ctl(VC_HOME, 0);
            else if (r < 34) ctl(VC_END, 0);
            else if (r < 36) ctl(VC_LEFT, rand() & 1);
            else if (r < 38) ctl(VC_RIGHT, rand() & 1);
            else if (r < 39) ctl(VC_DEL, 0);
            else if (rand() & 1) ClipCopy(rand() & 1);
            else if (g_staffEventCount[g_curPart] < 150) ClipPaste();
            if (g_undoCount) {
                DumpScore(b, sizeof b);
                n = g_undoCount;
                if (n == 1) {
                    static char c[20000];
                    NProcessClass_MSG_NC_UNDO(); DumpScore(c, sizeof c);
                    if (strcmp(a, c)) { CHECK(0, "Undo nach Schritt %d (%d)\n%s\n%s", i, r, a, c); break; }
                    NProcessClass_MSG_NC_REDO(); DumpScore(c, sizeof c);
                    if (strcmp(b, c)) { CHECK(0, "Redo nach Schritt %d (%d)", i, r); break; }
                }
            }
            if (i % 10 == 0) snap("29-zufall", 0, 1.0, TRUE);
            if (HitTest(rand() % 600, rand() % 800, &h)) CHECK(h.part < MAX_PARTS && h.pos <= g_staffEventCount[h.part], "HitTest");
        }
        mockMove = 0;
        snap("29-zufall", 0, 2.0, TRUE);
        printf("   Zwei Stimmen: geprueft (%d %d %d %d Ereignisse)\n", g_staffEventCount[0], g_staffEventCount[4], g_staffEventCount[1], g_staffEventCount[5]);
    }

    /* ---- 30. Staccato, Akzent, Halt auf der Fermate (2.8) ---- */
    {
        static char a[20000], b[20000];
        static dword on[2000], off[2000];
        FileHandle fh;
        PEvent *p;
        Mark m;
        word i, k, n, r;

        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("4c"); key('i');
        CHECK(E(0, 0)->NE_flags & EF_STACC, "I");
        key('i');
        CHECK(!(E(0, 0)->NE_flags & EF_STACC), "I zurueck");
        key('i'); key('y');
        CHECK((E(0, 0)->NE_flags & EF_ARTIC) == EF_ARTIC, "Y dazu");
        type(" "); key('i');
        CHECK(!(E(0, 1)->NE_flags & EF_ARTIC), "Staccato auf Pause");
        NProcessClass_MSG_NC_UNDO(); NProcessClass_MSG_NC_UNDO(); NProcessClass_MSG_NC_REDO();
        CHECK((E(0, 0)->NE_flags & EF_ARTIC) == EF_ARTIC, "Undo");
        type("de"); ctl(VC_LEFT, 1); ctl(VC_LEFT, 1); ctl(VC_LEFT, 1); key('i');

        /* Klang: Viertel c (kurz, betont), d, e mit Fermate, f; Tempo 100 */
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("4c"); key('i'); key('y'); type("def");
        memset(&m, 0, sizeof m); m.MK_expr = MX_FERMATA; MarkPut(0, 2, &m); Changed(TRUE);
        BuildPlay(0, 0);
        p = (PEvent *) MemLock(playListHandle);
        CHECK(playEventCount == 8, "Eintraege %d", playEventCount);
        CHECK(p[0].PE_time == 0 && p[1].PE_time == 300 && p[2].PE_time == 600, "Staccato: %ld %ld %ld", (long) p[0].PE_time, (long) p[1].PE_time, (long) p[2].PE_time);
        CHECK(p[0].PE_velocity == p[2].PE_velocity + 18, "Akzent: %d %d", p[0].PE_velocity, p[2].PE_velocity);
        CHECK(p[4].PE_time == 1200 && p[5].PE_time == 2400 && p[6].PE_time == 2400 && p[7].PE_time == 3000, "Fermate: %ld %ld %ld", (long) p[4].PE_time, (long) p[5].PE_time, (long) p[7].PE_time);
        MemUnlock(playListHandle);
        CHECK(HoldUnshift(100) == 100 && HoldUnshift(143) == 143 && HoldUnshift(144) == 143 &&
              HoldUnshift(191) == 143 && HoldUnshift(192) == 144, "Zeit zurueck");
        for (i = 0; i < 400; i++) if (HoldUnshift(HoldShift(i)) != i) { CHECK(0, "Hin und zurueck bei %d", i); break; }
        /* Gebunden: kein Staccato, sonst risse der Bogen */
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("4c"); key('i'); key('t'); type("c");
        LockAll(); CHECK(NoteEnd(0, 0) == 48, "Staccato am Haltebogen"); UnlockAll();

        /* Rundreise durch MIDI und Datei, auch mit Wiederholung, Triolen
         * und zweiter Stimme */
        for (r = 0; r < 40; r++) {
            static const char *du = "2488446";
            newScore(r & 1 ? PR_PIANO : PR_TREBLE, (r % 5) - 2, 4, 4, r % 3, "", "");
            for (k = 0; k < 2; k++) {
                if (k && !(r & 1)) break;
                g_curPart = k; g_curPos = 0; SelectNone();
                for (i = 0; i < 24; i++) { key(du[rand() % 7]); key("cdefgah"[rand() % 7]);
                    if (rand() % 3 == 0) key('i'); if (rand() % 4 == 0) key('y'); }
            }
            if (r & 2) { ctl(VC_HOME, 0); key('z'); for (i = 0; i < 12; i++) { key("48"[rand() & 1]); key("cdefgah"[rand() % 7]); if (rand() & 1) key('i'); } }
            if (r & 4) { memset(&m, 0, sizeof m); m.MK_bar = MB_END; MarkPut(0, 10, &m); }
            memset(&m, 0, sizeof m); m.MK_expr = MX_FERMATA; MarkPut(0, 5, &m); MarkPut(0, 15, &m);
            Changed(TRUE);
            /* den letzten Takt voll machen: MIDI kennt keine Pausen am Ende */
            fh = FileCreate("ARTIK.MID", 0, 0); NContentClass_MSG_NC_WRITE_MIDI(fh); FileClose(fh, 0);
            CHECK(!ImportMid("ARTIK.MID"), "Import");
            DumpScore(a, sizeof a);
            n = 0; for (k = 0; k < MAX_PARTS; k++) for (i = 0; i < g_staffEventCount[k]; i++) { on[n] = E(k, i)->NE_flags & EF_ARTIC; off[n++] = E(k, i)->NE_duration; }
            CHECK(n > 24, "zu wenig");
            fh = FileCreate("ARTIK.MID", 0, 0); NContentClass_MSG_NC_WRITE_MIDI(fh); FileClose(fh, 0);
            if (r < 8) { fh = FileCreate("ARTIK.NOT", 0, 0); NContentClass_MSG_NC_WRITE_FILE(fh); FileClose(fh, 0); }  /* der Nachbau gibt VM-Bloecke nicht frei */
            for (k = 0; k < (r < 8 ? 2 : 1); k++) {
                word q, w = 0;
                if (k) { fh = FileOpen("ARTIK.NOT", 0); NContentClass_MSG_NC_READ_FILE(fh); FileClose(fh, 0); }
                else CHECK(!ImportMid("ARTIK.MID"), "Import 2");
                DumpScore(b, sizeof b);
                if (strcmp(a, b)) { CHECK(0, "Runde %d/%d ungleich\n%s\n%s", r, k, a, b); break; }
                for (q = 0; q < MAX_PARTS; q++) for (i = 0; i < g_staffEventCount[q]; i++, w++)
                    if (on[w] != (E(q, i)->NE_flags & EF_ARTIC)) { CHECK(0, "Runde %d/%d: Zeichen an %d/%d", r, k, q, i); q = MAX_PARTS; break; }
            }
        }
        /* erste Rundreise genau: volle Takte, bekannte Noten */
        newScore(PR_TREBLE, 0, 4, 4, 0, "Staccato und Akzent", "");
        type("4cega|8ccee4ga|1c|2ha|r8gfer4^c2h |8gfed4cd2 ");
        g_inputTriplet = 0;
        for (i = 0; i < g_staffEventCount[0]; i++) if (!(E(0, i)->NE_flags & EF_REST)) E(0, i)->NE_flags |= (i % 3 == 0) ? EF_ARTIC : (i % 3 == 1) ? EF_STACC : EF_ACCENT;
        SlurRange(0, 4, 7);
        memset(&m, 0, sizeof m); m.MK_expr = MX_FERMATA; MarkPut(0, 3, &m); MarkPut(0, 10, &m);
        Changed(TRUE);
        DumpScore(a, sizeof a);
        fh = FileCreate("ARTIK.MID", 0, 0); NContentClass_MSG_NC_WRITE_MIDI(fh); FileClose(fh, 0);
        snap("30-artik", 0, 3.0, TRUE);
        CHECK(!ImportMid("ARTIK.MID"), "Import");
        DumpScore(b, sizeof b);
        CHECK(!strcmp(a, b), "Rundreise ungleich\n%s\n%s", a, b);
        for (i = 0; i < g_staffEventCount[0]; i++) if (!(E(0, i)->NE_flags & EF_REST)) CHECK((E(0, i)->NE_flags & EF_ARTIC) == ((i % 3 == 0) ? EF_ARTIC : (i % 3 == 1) ? EF_STACC : EF_ACCENT), "Zeichen %d", i);
        /* zwei Stimmen */
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("4^gahg|2ga"); ctl(VC_HOME, 0); key('z'); type("4eff8ed|2ce");
        for (k = 0; k < 8; k += 4) for (i = 0; i < g_staffEventCount[k]; i++) E(k, i)->NE_flags |= (i & 1) ? EF_STACC : EF_ARTIC;
        MarkPut(0, 5, &m); MarkPut(4, 6, &m);
        Changed(TRUE);
        snap("30-artik-zwei", 0, 3.0, TRUE);
        printf("   Staccato, Akzent, Fermate: geprueft\n");
    }

    /* ---- 31. Takt- und Tonartwechsel (2.10) ---- */
    {
        static char a[20000], b[20000];
        static Change ch[MAX_CHANGES];
        FileHandle fh;
        Mark m;
        word i, k, n, r, cn, rn; dword end; static MeterRegion rg[MAX_CHANGES + 1];
        dword t, u;

        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("4cdefgagfedcdcdef");
        CHECK(ChangePut(3, 2, 3, 4), "ChangePut");
        CHECK(g_changeCount == 1 && g_changes[0].CH_flags == (CHF_KEY | CHF_METER), "Wechsel fehlt");
        CHECK(MeasureStart(383) == 192 && NextBar(383) == 384 && MeasureStart(384) == 384 && NextBar(384) == 528 &&
              MeasureStart(700) == 672 && MeasureNumber(383) == 2 && MeasureNumber(384) == 3 && MeasureNumber(672) == 5, "Takte: %ld %d", (long) NextBar(384), MeasureNumber(672));
        CHECK(MeasureTime(5) == 672 && MeasureTime(1) == 0 && MeasureTime(2) == 192, "MeasureTime");
        ChangePut(5, 2, 4, 4);
        CHECK(g_changeCount == 2 && g_changes[1].CH_flags == CHF_METER, "zweiter Wechsel");
        ChangePut(3, 0, 4, 4);
        CHECK(g_changeCount == 1, "Wechsel zurueckgenommen: %d", g_changeCount);
        ChangesClear();
        /* Umkehrung in zufaelligen Tabellen */
        for (r = 0; r < 200; r++) {
            newScore(PR_TREBLE, rand() % 15 - 7, 1 + rand() % 12, 2 << (rand() % 3), 0, "", "");
            g_scoreHeader.SH_pickup = rand() % 3; ChangesResolve();
            for (i = 0; i < 12; i++) ChangePut(rand() % 30, rand() % 15 - 7, 1 + rand() % 12, 2 << (rand() % 3));
            for (i = MeasureNumber(0), t = 0; i < 45; i++) {
                CHECK(MeasureTime(i) == t && MeasureNumber(t) == i && MeasureStart(t) == t, "Runde %d Takt %d", r, i);
                u = NextBar(t);
                CHECK(u > t && NextBar(u - 1) == u && MeasureStart(u - 1) == t && MeasureNumber(u - 1) == i, "Strich %d/%d", r, i);
                if (fails) break;
                t = u;
            }
            if (fails) break;
        }
        /* Eingabe folgt der Tonart */
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        type("1f"); ChangePut(2, 1, 4, 4); Changed(TRUE); type("1f");
        CHECK(E(0, 0)->NE_alter[0] == 0 && E(0, 1)->NE_alter[0] == 1, "f wird in G-Dur fis");
        LockAll(); AccidentalReset(192);
        CHECK(!AccidentalShow(E(0, 1)->NE_step[0], 1, FALSE), "fis braucht in G-Dur kein Zeichen"); UnlockAll();
        /* Transponieren */
        CHECK(Transpose(TI_MAJ2, FALSE, TW_SCORE), "Transponieren");
        CHECK(g_scoreHeader.SH_key == 2 && g_changes[0].CH_key == 3, "Tonarten %d %d", g_scoreHeader.SH_key, g_changes[0].CH_key);
        NProcessClass_MSG_NC_UNDO();
        CHECK(g_scoreHeader.SH_key == 0 && g_changes[0].CH_key == 1, "Undo der Tonart");
        UndoPush(); ChangePut(2, 0, 4, 4); Changed(TRUE);
        CHECK(!g_changeCount, "weg");
        NProcessClass_MSG_NC_UNDO();
        CHECK(g_changeCount == 1 && g_regionCount == 2, "Undo des Wechsels");
        NProcessClass_MSG_NC_REDO();
        CHECK(!g_changeCount, "Redo des Wechsels");

        /* Bild: Klavier, viele Wechsel, einer am Zeilenende */
        newScore(PR_PIANO, 1, 4, 4, 2, "Takt- und Tonartwechsel", "");
        type("4g|gahd|ghag|8gahgahgah|8gahgah|4cdef|gahg|4cdef|4cdc|4def|2ga|2ch|1g|4cdef|1g|4cdef|1c");
        g_curPart = 1; g_curPos = 0; SelectNone();
        type("4g|1g|2gg|4g.g.g.|4g.g.|1c|1c|1c|2c.|2c.|1g|1g|1c|1c|1c|1c|1c");
        ChangePut(3, 1, 9, 8); ChangePut(4, 1, 6, 8); ChangePut(5, -3, 4, 4); ChangePut(8, 0, 3, 4); ChangePut(10, 4, 4, 4); ChangePut(13, 4, 2, 2); ChangePut(16, -2, 2, 2);
        memset(&m, 0, sizeof m); m.MK_bar = MB_START;
        Changed(TRUE);
        BarMarksPut(MeasureTime(5), MeasureTime(6), MB_START); BarMarksPut(MeasureTime(6), MeasureTime(7), MB_END);
        Changed(TRUE);
        snap("31-wechsel", 0, 3.0, FALSE);
        for (i = 1; i < g_layoutSystemCount; i++) { LockAll(); printf("   System %d ab Takt %d, Kopf %d\n", i, g_layoutSystems[i].SY_measure, HeaderMeter(g_layoutSystems[i].SY_firstColumn)); UnlockAll(); }

        /* Rundreisen: Schnappschuss, *.NOT, MIDI mit Wiederholung */
        for (r = 0; r < 240; r++) {
            static const byte dn[] = { 2, 4, 4, 8 };
            newScore(r & 1 ? PR_PIANO : PR_TREBLE, (r % 7) - 3, 4, 4, r % 3, "", "");
            cn = rand() % 6;
            for (i = 0; i < cn; i++) ChangePut(2 + rand() % 12, rand() % 13 - 6, 2 + rand() % 5, dn[rand() % 4]);
            Changed(TRUE);
            for (k = 0; k < 2; k++) {
                if (k && !(r & 1)) break;
                g_curPart = k; g_curPos = 0; SelectNone();
                for (i = 0; i < 50; i++) { key("2448"[rand() % 4]); key("cdefgah "[rand() % 8]); }
            }
            if (r & 2) { BarMarksPut(MeasureTime(3), MeasureTime(4), MB_START); BarMarksPut(MeasureTime(5), MeasureTime(6), MB_END); }
            Changed(TRUE);
            fh = FileCreate("WECHSEL.MID", 0, 0); NContentClass_MSG_NC_WRITE_MIDI(fh); FileClose(fh, 0);
            memcpy(ch, g_changes, sizeof ch); cn = g_changeCount;
            CHECK(!ImportMid("WECHSEL.MID"), "Import");
            CHECK(cn == g_changeCount && !memcmp(ch, g_changes, cn * sizeof(Change)), "MIDI: Wechsel %d statt %d", g_changeCount, cn);
            DumpScore(a, sizeof a);
            fh = FileCreate("WECHSEL.MID", 0, 0); NContentClass_MSG_NC_WRITE_MIDI(fh); FileClose(fh, 0);
            CHECK(!ImportMid("WECHSEL.MID"), "Import 2");
            DumpScore(b, sizeof b);
            if (strcmp(a, b)) { CHECK(0, "MIDI-Runde %d ungleich\n%s\n%s", r, a, b); break; }
            if (r < 6) {
                fh = FileCreate("WECHSEL.NOT", 0, 0); NContentClass_MSG_NC_WRITE_FILE(fh); FileClose(fh, 0);
                newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
                CHECK(!g_changeCount, "neu: noch Wechsel da");
                fh = FileOpen("WECHSEL.NOT", 0); NContentClass_MSG_NC_READ_FILE(fh); FileClose(fh, 0);
                DumpScore(b, sizeof b);
                CHECK(!strcmp(a, b) && cn == g_changeCount && !memcmp(ch, g_changes, cn * sizeof(Change)), "NOT-Runde %d", r);
            }
            for (i = 0, end = 0; i < MAX_PARTS; i++) if (g_staffEventCount[i] && EventOnset(i, g_staffEventCount[i]) > end) end = EventOnset(i, g_staffEventCount[i]);
            rn = g_regionCount; memcpy(rg, g_regions, sizeof rg);
            /* fremde Datei: unsere Bloecke unkenntlich machen */
            if (!(r & 2)) {
                FILE *f = fopen("out/WECHSEL.MID", "rb+"); static byte raw[60000]; long len = fread(raw, 1, sizeof raw, f), q;
                word on = 0;
                for (q = 0; q + 3 < len; q++) if (raw[q] == 0x7d && raw[q + 1] == 'N') raw[q + 1] = 'x';
                rewind(f); fwrite(raw, 1, len, f); fclose(f);
                CHECK(!ImportMid("WECHSEL.MID"), "fremd");
                for (i = 0, n = 0, cn = 0; i < rn; i++) {
                    if (!rg[i].RG_flags || rg[i].RG_start >= end) continue;
                    cn++;
                    k = ChangeAt(rg[i].RG_start);
                    if (k && g_regions[k].RG_flags == rg[i].RG_flags && g_regions[k].RG_key == rg[i].RG_key &&
                        g_regions[k].RG_num == rg[i].RG_num && g_regions[k].RG_measure == rg[i].RG_measure) n++;
                }
                if (n != cn) { CHECK(0, "fremde Datei %d: %d von %d Wechseln", r, n, cn); for (i = 0; i < cn; i++) printf(" %d:%d/%d,%d(%d)", ch[i].CH_measure, ch[i].CH_num, ch[i].CH_den, ch[i].CH_key, ch[i].CH_flags);
                    printf(" | %d/%d", g_scoreHeader.SH_meterNum, g_scoreHeader.SH_meterDen); for (i = 0; i < g_changeCount; i++) printf(" %d:%d/%d,%d(%d)", g_changes[i].CH_measure, g_changes[i].CH_num, g_changes[i].CH_den, g_changes[i].CH_key, g_changes[i].CH_flags); printf("\n"); }
                (void) on;
            }
        }
        /* fremder Auftakt: 1/4, dann 4/4 */
        newScore(PR_TREBLE, 0, 1, 4, 0, "", "");
        ChangePut(2, 0, 4, 4); Changed(TRUE);
        type("4gcdefgagf");
        fh = FileCreate("WECHSEL.MID", 0, 0); NContentClass_MSG_NC_WRITE_MIDI(fh); FileClose(fh, 0);
        { FILE *f = fopen("out/WECHSEL.MID", "rb+"); static byte raw[9000]; long len = fread(raw, 1, sizeof raw, f), q;
          for (q = 0; q + 3 < len; q++) if (raw[q] == 0x7d && raw[q + 1] == 'N') raw[q + 1] = 'x';
          rewind(f); fwrite(raw, 1, len, f); fclose(f); }
        CHECK(!ImportMid("WECHSEL.MID") && g_scoreHeader.SH_pickup == 2 && g_scoreHeader.SH_meterNum == 4 && !g_changeCount, "Auftakt als kurzer Takt: %d, %d/%d, %d", g_scoreHeader.SH_pickup, g_scoreHeader.SH_meterNum, g_scoreHeader.SH_meterDen, g_changeCount);
        printf("   Takt- und Tonartwechsel: geprueft\n");
    }

    /* ---- 32. Wechsel wandern mit, Gabeln, Liedtext der 2. Stimme (2.11) ---- */
    {
        static char a[30000], b[30000];
        char *tp;
        word i, k, r, m0;
        FileHandle fh;
#define TXT(p) (tp = (char *) MemLock(g_lyricsHandle[p]), MemUnlock(g_lyricsHandle[p]), tp)
#define CM(i) g_changes[i].CH_measure
#define CHK(x, y) CHECK(CM(0) == x && CM(1) == y, "Zeile %d: Wechsel in %d, %d statt %d, %d", __LINE__, CM(0), CM(1), x, y)
#define PIECE() do { newScore(PR_TREBLE, 0, 4, 4, 0, "", ""); type("4cdefgagfcdefgagfcdefgagfcdefgagf"); \
            ChangePut(4, 2, 4, 4); ChangePut(6, 2, 3, 4); Changed(TRUE); } while (0)
        PIECE(); g_curPos = 4; SelectNone(); type("4cccc"); CHK(5, 7);           /* Takt eingefuegt */
        NProcessClass_MSG_NC_UNDO(); type("4c"); CHK(5, 7);
        PIECE(); g_curPos = 4; SelectNone(); type("1c"); CHK(5, 7);
        for (i = 0; i < 4; i++) ctl(VC_BACKSPACE, 0);
        CHECK(CM(0) < 5, "zurueck");
        PIECE(); g_curPos = 8; SelectNone(); for (i = 0; i < 4; i++) ctl(VC_BACKSPACE, 0); CHK(3, 5);
        type("4cdef"); CHK(4, 6);                                                 /* Takt neu geschrieben */
        PIECE(); g_curPos = 12; SelectNone(); ctl(VC_BACKSPACE, 0); CHK(4, 6); type("4c"); CHK(4, 6);
        PIECE(); g_curPos = 12; SelectNone(); type("4cccc"); CHK(4, 7);           /* gehoert zum neuen Abschnitt */
        PIECE(); g_curPos = 12; SelectNone(); for (i = 0; i < 4; i++) ctl(VC_BACKSPACE, 0); CHK(3, 5);
        type("4cdef"); CHK(4, 6); type("4cdef"); CHK(4, 7);                       /* Takt vor dem Wechsel */
        PIECE(); g_curPos = 32; SelectNone(); type("4cdefcdef"); CHK(4, 6);       /* anhaengen */
        PIECE(); g_curPos = 16; SelectNone(); type("4ccc"); CHK(4, 7); type("4c"); CHK(4, 7);
        PIECE(); g_curPos = 0; SelectNone(); for (i = 0; i < 4; i++) ctl(VC_DEL, 0); CHK(3, 5);
        for (i = 0; i < 8; i++) ctl(VC_DEL, 0);
        CHECK(CM(0) == 2 && CM(1) > 2, "nie auf Takt 1: %d %d", CM(0), CM(1));
        g_curPos = 0; type("4cdefcdefcdef"); CHK(4, 6);
        /* Notenwert aendern: zwei Viertel werden Halbe, dann noch zwei */
        PIECE(); selectionAnchor = 0; g_selectedEvent = 1; g_curPos = 2; key('2'); CHK(4, 6);
        selectionAnchor = 2; g_selectedEvent = 3; g_curPos = 4; key('2'); CHK(5, 7);
        /* andere Notenzeile ohne Einfluss; am Ende stehender Wechsel */
        newScore(PR_PIANO, 0, 4, 4, 0, "", ""); type("1ccc"); ChangePut(4, 1, 4, 4); Changed(TRUE);
        type(">"); g_curPos = 0; SelectNone(); type("1ccccc"); CHECK(CM(0) == 4, "linke Hand: %d", CM(0));
        g_curPart = 0; g_curPos = 3; SelectNone(); ctl(VC_BACKSPACE, 0); CHECK(CM(0) == 3, "Ende weg: %d", CM(0));
        type("1cc"); CHECK(CM(0) == 4, "Ende wieder da: %d", CM(0));
        /* Zufall: einfuegen und loeschen; die Note am Wechsel bleibt nah */
        for (r = 0; r < 60; r++) {
            NEvent *ev; word at, half;
            dword t;
            PIECE();
            ev = (NEvent *) MemLock(g_staffEventsHandle[0]); ev[12].NE_step[0] = 30; MemUnlock(g_staffEventsHandle[0]);
            for (i = 0; i < 60; i++) {
                ev = (NEvent *) MemLock(g_staffEventsHandle[0]);
                for (at = 0; at < g_staffEventCount[0] && ev[at].NE_step[0] != 30; at++) ;
                MemUnlock(g_staffEventsHandle[0]);
                if (at >= g_staffEventCount[0]) break;
                g_curPos = rand() % (at + 1); SelectNone();
                if (rand() % 2 && g_curPos < at) { if (at > 8) ctl(VC_DEL, 0); }
                else if (g_curPos < at || EventOnset(0, at) < MeasureTime(CM(0))) { key("1248"[rand() % 4]); key('c'); at++; if (g_staffEventCount[0] > 200) break; }
                ev = (NEvent *) MemLock(g_staffEventsHandle[0]);
                for (at = 0; at < g_staffEventCount[0] && ev[at].NE_step[0] != 30; at++) ;
                MemUnlock(g_staffEventsHandle[0]);
                t = EventOnset(0, at); half = 96;
                m0 = CM(0);
                CHECK(CM(1) > m0 && m0 >= 2, "Ordnung %d %d", m0, CM(1));
                if (m0 > 2) CHECK(labs((long) t - (long) MeasureTime(m0)) <= half, "Runde %d/%d: Note bei %ld, Wechsel %ld", r, i, (long) t, (long) MeasureTime(m0));
                if (fails) break;
            }
            if (fails) break;
        }

        /* Gabeln */
#define EXPR(e) (LockAll(), m0 = ExprOf(0, e), UnlockAll(), m0)
#define MARK(x, y) do { selectionAnchor = x; g_selectedEvent = y; g_curPos = (y) + 1; } while (0)
        newScore(PR_TREBLE, 0, 4, 4, 0, "Gabeln", ""); type("4cdefgagfcdefgagf");
        MARK(0, 3); key('<');
        CHECK(EXPR(0) == MX_CRESC && EXPR(3) == MX_HAIREND, "cresc %x %x", EXPR(0), EXPR(3));
        MARK(3, 7); key('>');
        CHECK(EXPR(0) == MX_CRESC && EXPR(3) == MX_DIM && EXPR(7) == MX_HAIREND, "dim %x", EXPR(3));
        snap("32-gabeln", 0, 2.0, FALSE);
        MARK(0, 3); key('<');
        CHECK(EXPR(0) == 0 && EXPR(3) == MX_DIM && EXPR(7) == MX_HAIREND, "weg %x %x %x", EXPR(0), EXPR(3), EXPR(7));
        MARK(5, 9); key('<');
        CHECK(EXPR(3) == MX_DIM && EXPR(5) == MX_CRESC && EXPR(7) == 0 && EXPR(9) == MX_HAIREND, "ueberlappt %x %x %x", EXPR(5), EXPR(7), EXPR(9));
        MARK(1, 4); key('<');
        CHECK(EXPR(1) == MX_CRESC && EXPR(3) == 0 && EXPR(4) == MX_HAIREND && EXPR(5) == MX_CRESC, "ueber den Anfang %x %x", EXPR(3), EXPR(4));
        MARK(1, 4); key('<');
        CHECK(!EXPR(1) && !EXPR(4), "ganz weg");
        MARK(12, 12); key('>');
        CHECK(((NEvent *) MemLock(g_staffEventsHandle[0]))[12].NE_flags & EF_ACCENT, "einzeln: Akzent"); MemUnlock(g_staffEventsHandle[0]);
        NProcessClass_MSG_NC_DIM(); CHECK(EXPR(12) == MX_DIM, "Menue");
        NProcessClass_MSG_NC_DIM(); CHECK(EXPR(12) == 0, "Menue aus");
        for (i = 0; i < 400; i++) {
            word x = rand() % 16, y = rand() % 16, open = 0;
            if (x > y) { k = x; x = y; y = k; }
            if (x == y) continue;
            MARK(x, y); key("<>"[rand() & 1]);
            for (k = 0; k < 16; k++) {
                byte h = EXPR(k) & MX_HAIR;
                if (h == MX_HAIREND) { CHECK(open, "Ende ohne Anfang bei %d (%d-%d)", k, x, y); open = 0; }
                else if (h) open = 1;
            }
            if (fails) break;
        }

        /* Liedtext beider Stimmen */
        newScore(PR_TREBLE, 1, 4, 4, 0, "Zwei Texte", ""); type("4gahgahag"); g_curPos = 0; SelectNone(); key('z'); type("4dddgddcd");
        g_mouseMode = MM_TEXT;
        { Sys *q; sword x, y; LockAll(); q = &g_layoutSystems[0]; x = ColumnX(0, 0); y = q->SY_lyricsY[0]; UnlockAll();
          CHECK(TextClick(PageLeft(0) + x / UNITS_PER_POINT, PageTop(0) + y / UNITS_PER_POINT + 3), "Klick"); }
        CHECK(g_lyricPart == 4, "Klick: Stimme des Cursors, %d", g_lyricPart);
        keys("un-ten singt der Bass");
        ctl(VC_PREVIOUS, 0);
        CHECK(g_lyricPart == 0 && g_lyricSyllableIndex == 4, "Bild auf: %d/%d", g_lyricPart, g_lyricSyllableIndex);
        ctl(VC_HOME, 0); keys("o-ben die an-dern "); ctl(VC_DOWN, 0); ctl(VC_HOME, 0); keys("zwei-te Stro-phe");
        ctl(VC_NEXT, 0); CHECK(g_lyricPart == 4, "Bild ab");
        CHECK(!strcmp(TXT(4), "un-ten singt der Bass"), "Text 2: %s", TXT(4));
        g_textEditingActive = FALSE; g_mouseMode = MM_POINTER; Changed(TRUE);
        CHECK(g_verseCount[0] == 2 && g_verseCount[4] == 1, "Zeilen %d %d", g_verseCount[0], g_verseCount[4]);
        snap("32-texte", 0, 2.0, FALSE);
        /* Klick auf die Zeilen */
        for (i = 0; i < 4; i++) {
            Sys *q; sword x, y; LockAll(); q = &g_layoutSystems[0]; x = ColumnX(0, 96); y = q->SY_lyricsY[0] + i * LyricsLineHeight() + LyricsLineHeight() / 2; UnlockAll();
            g_curPart = 0; g_curPos = 0;
            TextClick(PageLeft(0) + x / UNITS_PER_POINT, PageTop(0) + y / UNITS_PER_POINT);
            CHECK(g_lyricPart == (i == 2 ? 4 : 0) && g_lyricVerse == (i == 1 ? 1 : i == 3 ? 2 : 0) && g_lyricSyllableIndex == 2, "Klick Zeile %d: %d/%d/%d", i, g_lyricPart, g_lyricVerse, g_lyricSyllableIndex);
        }
        g_textEditingActive = FALSE;
        strcpy(a, TXT(0)); strcpy(b, TXT(4));
        UndoPush(); LyricsSet(4, "weg", 3); Changed(TRUE); NProcessClass_MSG_NC_UNDO();
        CHECK(!strcmp(a, TXT(0)) && !strcmp(b, TXT(4)), "Undo: %s", TXT(4));
        NProcessClass_MSG_NC_REDO(); CHECK(!strcmp(TXT(4), "weg"), "Redo"); NProcessClass_MSG_NC_UNDO();
        fh = FileCreate("TEXTE.NOT", 0, 0); NContentClass_MSG_NC_WRITE_FILE(fh); FileClose(fh, 0);
        newScore(PR_TREBLE, 0, 4, 4, 0, "", ""); CHECK(!g_lyricsLength[4], "neu");
        fh = FileOpen("TEXTE.NOT", 0); NContentClass_MSG_NC_READ_FILE(fh); FileClose(fh, 0);
        CHECK(!strcmp(a, TXT(0)) && !strcmp(b, TXT(4)), "NOT: %s", TXT(4));
        fh = FileCreate("TEXTE.MID", 0, 0); NContentClass_MSG_NC_WRITE_MIDI(fh); FileClose(fh, 0);
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        CHECK(!ImportMid("TEXTE.MID"), "MIDI"); CHECK(!strcmp(a, TXT(0)) && !strcmp(b, TXT(4)), "MIDI: %s | %s", TXT(0), TXT(4));
        printf("   Mitwandern, Gabeln, zweiter Liedtext: geprueft\n");
    }

    /* MusicXML (2.15): die Probedatei aus musicxml/make_probe.py, als Text,
     * in UTF-16, gepackt und ungepackt im Archiv, und beschaedigt */
    {
        static const char *files[] = { "PROBE.XML", "PROBE16.XML", "PROBE.MXL", "PROBE0.MXL", "RUND.XML" };
        /* Beginn:Dauer/Merkmale=Toene xVortrag [Akkord] bTaktzeichen */
        static const char *want[] = {
            "0:48/0=62 48:48/0=67x82[G]b1 96:48/0=69x4 144:96/0=71[Am7] 240:16/8=72x8b6 256:16/8=71 272:16/8=69 "
            "288:72/97=67x18 360:24/0=66 384:48/4=67 432:192/0=67x1b8 624:144/1=65[D7/F#]b10 ",
            "0:48/2 48:96/0=74 144:96/0=67 240:192/0=76 432:192/0=74 624:144/1=65 ",
            "0:48/2 48:192/0=43,47,50 240:144/5=48 384:24/0=48 408:24/0=50 432:192/0=43 624:144/1=41 ", "",
            0,                                  /* unsichtbare Pausen mit [C] */
            "0:48/18 48:192/0=71 240:96/18 336:96/0=72 ", "", "" };
        static char got[2000];
        FileHandle fh; dword r, t; word err, p, i, k; int n, hit;
        for (n = 0; n < 5; n++) {
            newScore(PR_TREBLE, 0, 4, 4, 0, "alt", "");
            fh = FileOpen(files[n], 0); r = NContentClass_MSG_NC_XML_SCAN(fh); FileClose(fh, 0);
            CHECK(r == (3UL << 16 | FERR_OK), "%s: Uebersicht %lx", files[n], (long) r);
            fh = FileOpen(files[n], 0); err = NContentClass_MSG_NC_XML_IMPORT(fh, 3); FileClose(fh, 0);
            CHECK(err == ((n < 4) ? IMW_GRACE : 0), "%s: Ergebnis %x", files[n], err);
            CHECK(g_scoreHeader.SH_pickup == 2 && g_scoreHeader.SH_key == 1 && g_scoreHeader.SH_tempo == 84 && g_scoreHeader.SH_staffCount == 3,
                  "%s: Kopf", files[n]);
            CHECK(!strcmp(g_scoreHeader.SH_title, "Die Probe") && !strcmp(g_scoreHeader.SH_composer, "J. M\x9a""ller") &&
                  !strcmp(g_scoreText.lyricist, "Volksgut & mehr"), "%s: Titel", files[n]);
            CHECK(g_regionCount == 2 && g_regions[1].RG_start == 624 && g_regions[1].RG_num == 3 && g_regions[1].RG_key == -1, "%s: Wechsel", files[n]);
            for (p = 0; p < 8; p++) {
                NEvent *ev = (NEvent *) MemLock(g_staffEventsHandle[p]); char *o = got; *o = 0; hit = 0;
                for (t = 0, i = 0; i < g_staffEventCount[p]; i++) {
                    Mark m; MarkGet(p, i, &m);
                    o += sprintf(o, "%ld:%d/%d", (long) t, (int) EventTicks(&ev[i]), ev[i].NE_flags);
                    for (k = 0; k < ev[i].NE_count && !(ev[i].NE_flags & EF_REST); k++) o += sprintf(o, "%c%d", k ? ',' : '=', (int) StepMidi(ev[i].NE_step[k], ev[i].NE_alter[k]));
                    if (m.MK_expr) o += sprintf(o, "x%x", m.MK_expr);
                    if (m.MK_chord[0]) o += sprintf(o, "[%s]", m.MK_chord);
                    if (m.MK_bar) o += sprintf(o, "b%x", m.MK_bar);
                    *o++ = ' '; *o = 0;
                    if (t == 528 && !strcmp(m.MK_chord, "C")) hit++;
                    t += EventTicks(&ev[i]);
                }
                MemUnlock(g_staffEventsHandle[p]);
                CHECK(want[p] ? !strcmp(got, want[p]) : hit == 1, "%s, Stimme %d: %s", files[n], p, got);
            }
            CHECK(!strcmp((char *) MemLock(g_lyricsHandle[0]), "Der M\x9an-che ist\rSeht ihr den Mond"), "%s: Liedtext", files[n]);
            MemUnlock(g_lyricsHandle[0]);
            if (!n) {       /* 2.16: speichern; als letzte Datei kommt sie wieder herein */
                fh = FileCreate("RUND.XML", 0, 0);
                CHECK(NContentClass_MSG_NC_WRITE_XML(fh), "MusicXML speichern");
                FileClose(fh, 0);
            }
            NProcessClass_MSG_NC_UNDO();
            CHECK(!strcmp(g_scoreHeader.SH_title, "alt") && g_scoreHeader.SH_staffCount == 1, "%s: Rueckgaengig", files[n]);
        }
        fh = FileOpen("PROBEX.MXL", 0); r = NContentClass_MSG_NC_XML_SCAN(fh); FileClose(fh, 0);
        CHECK((r & 0xffff) == FERR_FORMAT, "beschaedigtes Archiv: %lx", (long) r);
        fh = FileOpen("PROBE.MXL", 0); NContentClass_MSG_NC_XML_SCAN(fh); FileClose(fh, 0);
        fh = FileOpen("PROBE.MXL", 0); NContentClass_MSG_NC_XML_IMPORT(fh, 2); FileClose(fh, 0);
        CHECK(g_scoreHeader.SH_staffCount == 2 && g_staffEventCount[1] == 7, "nur Klavier: %d", g_staffEventCount[1]);
        snap("33-musicxml", 0, 2.0, FALSE);
        /* Speichern: Eine Note ueber den Taktstrich wird geteilt und gebunden,
         * die Triole bleibt eine, "H7" ist ein B mit 7 */
        newScore(PR_TREBLE, 0, 4, 4, 0, "", "");
        keys("2c.2d");
        {
            Mark m; static char text[20000]; size_t len;
            MarkGet(0, 0, &m); strcpy(m.MK_chord, "H7"); MarkPut(0, 0, &m);
            Changed(TRUE);
            fh = FileCreate("TEIL.XML", 0, 0); CHECK(NContentClass_MSG_NC_WRITE_XML(fh), "TEIL.XML"); FileClose(fh, 0);
            { FILE *f = fopen("out/TEIL.XML", "rb"); len = fread(text, 1, sizeof(text) - 1, f); text[len] = 0; fclose(f); }
            CHECK(strstr(text, "<root-step>B</root-step></root><kind text=\"7\">dominant</kind>") != NULL, "Akkord H7");
            fh = FileOpen("TEIL.XML", 0); NContentClass_MSG_NC_XML_SCAN(fh); FileClose(fh, 0);
            fh = FileOpen("TEIL.XML", 0); NContentClass_MSG_NC_XML_IMPORT(fh, 1); FileClose(fh, 0);
            { NEvent *ev = (NEvent *) MemLock(g_staffEventsHandle[0]);
              CHECK(g_staffEventCount[0] >= 3 && EventTicks(&ev[0]) == 144 && EventTicks(&ev[1]) == 48 && (ev[1].NE_flags & EF_TIE) &&
                    EventTicks(&ev[2]) == 48 && ev[1].NE_step[0] == ev[2].NE_step[0], "ueber den Taktstrich: %d", g_staffEventCount[0]);
              MemUnlock(g_staffEventsHandle[0]); }
        }
        printf("   MusicXML: geprueft\n");
    }

    /* Capella (2.17): die Probedatei aus musicxml/make_capella.py */
    {
        static const char *want[] = {
            "0:48/0=62 48:48/0=67x82[G]b1 96:48/0=69x4 144:96/0=71[Em7] 240:16/8=72x8b6 256:16/8=71 272:16/8=69 "
            "288:72/97=67x18 360:24/0=66 384:48/4=67 432:192/0=67x1b8 624:144/1=65b10 ",
            "0:48/2 48:96/0=74 144:96/0=67 240:192/0=76 432:192/0=74 624:144/1=65 ",
            "0:48/2 48:192/0=43,47,50 240:144/5=48 384:24/0=48 408:24/0=50 432:192/2 624:144/1=41 ", "", "",
            "0:48/2 48:192/0=71 240:96/18 336:96/0=72 ", "", "" };
        static char got[2000];
        FileHandle fh; dword r, t; word err, p, i, k;
        newScore(PR_TREBLE, 0, 4, 4, 0, "alt", "");
        fh = FileOpen("PROBE.CAP", 0); r = NContentClass_MSG_NC_XML_SCAN(fh); FileClose(fh, 0);
        CHECK(r == (3UL << 16 | FERR_OK), "Capella: Uebersicht %lx", (long) r);
        fh = FileOpen("PROBE.CAP", 0); err = NContentClass_MSG_NC_XML_IMPORT(fh, 7); FileClose(fh, 0);
        CHECK(err == IMW_GRACE, "Capella: Ergebnis %x", err);
        CHECK(g_scoreHeader.SH_pickup == 2 && g_scoreHeader.SH_key == 1 && g_scoreHeader.SH_tempo == 84 && g_scoreHeader.SH_staffCount == 3 &&
              g_scoreHeader.SH_clef[2] == CLEF_F, "Capella: Kopf");
        CHECK(!strcmp(g_scoreHeader.SH_title, "Die Probe") && !strcmp(g_scoreHeader.SH_composer, "J. M\x9a""ller"), "Capella: Titel");
        CHECK(g_regionCount == 2 && g_regions[1].RG_start == 624 && g_regions[1].RG_num == 3 && g_regions[1].RG_key == -1, "Capella: Wechsel");
        for (p = 0; p < 8; p++) {
            NEvent *ev = (NEvent *) MemLock(g_staffEventsHandle[p]); char *o = got; *o = 0;
            for (t = 0, i = 0; i < g_staffEventCount[p]; i++) {
                Mark m; MarkGet(p, i, &m);
                o += sprintf(o, "%ld:%d/%d", (long) t, (int) EventTicks(&ev[i]), ev[i].NE_flags);
                for (k = 0; k < ev[i].NE_count && !(ev[i].NE_flags & EF_REST); k++) o += sprintf(o, "%c%d", k ? ',' : '=', (int) StepMidi(ev[i].NE_step[k], ev[i].NE_alter[k]));
                if (m.MK_expr) o += sprintf(o, "x%x", m.MK_expr);
                if (m.MK_chord[0]) o += sprintf(o, "[%s]", m.MK_chord);
                if (m.MK_bar) o += sprintf(o, "b%x", m.MK_bar);
                *o++ = ' '; *o = 0;
                t += EventTicks(&ev[i]);
            }
            MemUnlock(g_staffEventsHandle[p]);
            CHECK(!strcmp(got, want[p]), "Capella, Stimme %d: %s", p, got);
        }
        CHECK(!strcmp((char *) MemLock(g_lyricsHandle[0]), "Der M\x9an-che ist\rSeht ihr den Mond"), "Capella: Liedtext");
        MemUnlock(g_lyricsHandle[0]);
        fh = FileOpen("ALT.CAP", 0); r = NContentClass_MSG_NC_XML_SCAN(fh); FileClose(fh, 0);
        CHECK((r & 0xffff) == FERR_FORMAT, "alte Capella-Datei: %lx", (long) r);
        printf("   Capella: geprueft\n");
    }

    /* Auftakt: 2 Achtel = 1 Viertel, erster Taktstrich nach 48 Ticks */
    newScore(PR_TREBLE, 0, 4, 4, 2, "", "");
    type("4gcdef");
    CHECK(PickupTicks() == 48 && NextBar(0) == 48 && MeasureNumber(48) == 1, "Viertel-Auftakt falsch");

    NProcessClass_MSG_GEN_PROCESS_CLOSE_APPLICATION();
    printf("%s (%d Fehler)\n", fails ? "FEHLER" : "alles gut", fails);
    return fails != 0;
}
