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
    fprintf(LOG, "SIZE %d %d\n", (int) (595 * z), (int) (842 * z));
    fprintf(LOG, "AREA 0 15 0 0\nFRECT 0 0 9999 9999\nSCALE %f %f\n", z / 8, z / 8);
    DrawPage(1, pg, screen, -32000, 32000);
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
    fprintf(LOG, "SIZE %d %d\n", DocW(), DocH() > 1300 ? 1300 : DocH());
    NScoreClass_MSG_VIS_DRAW(1);
    fclose(LOG);
    LOG = fopen("/dev/null", "w");
}

static void run(dword ticks)
{
    dword i;
    for (i = 0; i < ticks; i++) {
        mockTime++;
        if (timerPending) NProcessClass_MSG_NP_PUMP();
        if (seqTimer) NContentClass_MSG_NC_TICK();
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
    NContentClass_MSG_NC_NEW();
    ApplyPreset(preset);
    hdr.key = key_;
    hdr.tsNum = num;
    hdr.tsDen = den;
    hdr.pickup = pickup;
    strcpy(hdr.title, title);
    strcpy(hdr.composer, comp);
    Changed(TRUE);
}

static NEvent *E(word s, word e) { return (NEvent *) memTab[stH[s]] + e; }

int main(void)
{
    word s, e;
    FileHandle fh;
    long c0;

    LOG = fopen("/dev/null", "w");
    NProcessClass_MSG_GEN_PROCESS_OPEN_APPLICATION();
    sPreview = 0;
    CHECK(nSys == 1 && nPages == 1, "Start: leere Partitur nicht gesetzt (%d Systeme)", nSys);
    snap("00-start", 0, 1.0, TRUE);

    /* ---------- 1. Alle meine Entchen: Eingabe, Oktavwahl, Takte ---------- */
    newScore(PR_TREBLE, 0, 4, 4, 0, "Alle meine Entchen", "Volkslied");
    type("4cdef2gg|4aaaa1g|4aaaa1g|4ffff2ee|4dddd1c");
    CHECK(stN[0] == 27, "Entchen: %d Ereignisse statt 27", stN[0]);
    CHECK(E(0, 0)->st[0] == 0 && E(0, 4)->st[0] == 4 && E(0, 6)->st[0] == 5,
          "Entchen: Tonhoehen c' g' a' falsch (%d %d %d)", E(0, 0)->st[0], E(0, 4)->st[0], E(0, 6)->st[0]);
    CHECK(E(0, 4)->dur == DU_2 && E(0, 10)->dur == DU_1, "Entchen: Notenwerte falsch");
    LockAll();
    {
        int bars = 0;
        word c;
        for (c = 0; c < nCol; c++) if (col[c].kind == COL_BAR) bars++;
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
    CHECK(E(0, 0)->st[0] == 8 && E(0, 1)->st[0] == 4, "Menuett: d'' g' falsch (%d %d)",
          E(0, 0)->st[0], E(0, 1)->st[0]);
    CHECK(E(0, 12)->st[0] == 10 && E(0, 12)->al[0] == 1, "Menuett: fis'' falsch");
    CHECK(E(0, stN[0] - 1)->dur == DU_2 && (E(0, stN[0] - 1)->fl & EF_DOT), "Menuett: a' nicht punktiert");
    type(">2g^4a|2h.|2c.|2h.|2a.|2g.|4d^hg|2d^.");
    ctl(VC_LEFT, 1);                        /* letzte Note markieren */
    key('G');                               /* Akkordton (Umschalt) dazu */
    ctl(VC_END, 0);
    ctl(VC_PREVIOUS, 0);                    /* zurueck nach oben */
    snap("02-menuett", 0, 1.5, TRUE);
    CHECK(E(1, 0)->st[0] == -3 && E(1, 2)->st[0] == -1, "Bass: erstes g falsch (%d)", E(1, 0)->st[0]);
    {
        word t = 0;
        for (e = 0; e < stN[1]; e++) if (E(1, e)->n == 2) t++;
        CHECK(t == 1, "Menuett: %d Akkorde statt 1", t);
    }
    CHECK(curStaff == 0, "Bild hoch: Cursor nicht oben");

    /* Maus: auf die erste Note der oberen Zeile klicken -> markiert */
    LockAll();
    {
        sword x = DOC_M + ColX(0, 0) / UPP;
        sword y = PageTop(0) + (sys[0].sy[0] + sp * 4 - (2 - 2) * sp / 2 - sp) / UPP;
        MouseReturnParams r;
        UnlockAll();
        NScoreClass_MSG_META_START_SELECT(x, y, 0, &r);
        CHECK(curStaff == 0 && selEv == 0, "Maus: erste Note nicht markiert (Zeile %d, sel %d)", curStaff, selEv);
        key('2');                           /* markierte Note wird Halbe */
        CHECK(E(0, 0)->dur == DU_2, "Maus+2: Notenwert nicht geaendert");
        NContentClass_MSG_NC_UNDO();
        CHECK(E(0, 0)->dur == DU_4, "Rueckgaengig ging nicht");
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
        word n0 = stN[0], n1 = stN[1];
        NEvent a = *E(0, 3);
        NContentClass_MSG_NC_NEW();
        fh = FileOpen("MENUETT.NOT", 0);
        CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK, "Laden fehlgeschlagen");
        FileClose(fh, 0);
        CHECK(stN[0] == n0 && stN[1] == n1 && !memcmp(&a, E(0, 3), sizeof a) &&
              hdr.key == 1 && hdr.tsNum == 3 && !strcmp(hdr.title, "Menuett in G"),
              "Geladene Partitur weicht ab");
    }
    /* Abspielen mit Klang */
    sPreview = 0;
    c0 = capN;
    StartPlay(FALSE);
    CHECK(playing && nPlay > 50, "Abspielen startet nicht (%d Ereignisse)", nPlay);
    run(60 * 3);
    snap("02c-menuett-wiedergabe", 0, 1.5, TRUE);
    run(60 * 30);
    CHECK(!playing, "Wiedergabe endet nicht");
    wav("menuett", c0, capN);
    printf("Menuett: %ld Abtastwerte Klang (%.1f s), %d Abspiel-Ereignisse\n",
           capN - c0, (capN - c0) / 11025.0, nPlay);

    /* ---------- 3. Choral, F-Dur, Auftakt, Chor SATB ---------- */
    newScore(PR_CHOIR, -1, 4, 4, 2, "Lobe den Herren", "Stralsund 1665");
    hdr.tsNum = 3;  hdr.pickup = 0;          /* 3/4 ohne Auftakt */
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
    printf("Etude: %d Systeme, %d Seiten\n", nSys, nPages);
    CHECK(nPages >= 2, "Etude: nur %d Seite", nPages);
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
    sMouse = MM_NOTE;
    {
        MouseReturnParams r;
        sword top, x;
        LockAll();
        top = sys[0].sy[0];
        x = DOC_M + (col[0].x) / UPP;
        UnlockAll();
        /* auf die mittlere Linie (h') der oberen Zeile */
        NScoreClass_MSG_META_START_SELECT(x, PageTop(0) + (top + sp * 2) / UPP, 0, &r);
        CHECK(stN[0] == 1 && E(0, 0)->st[0] == 6, "Maus: h' nicht gesetzt (%d, %d)", stN[0], E(0, 0)->st[0]);
        /* auf den Kopf geklickt, aber zwei Stufen hoeher (d''): Akkordton */
        LockAll();
        x = DOC_M + ColX(0, 0) / UPP;
        UnlockAll();
        NScoreClass_MSG_META_START_SELECT(x, PageTop(0) + (top + sp) / UPP, 0, &r);
        CHECK(stN[0] == 1 && E(0, 0)->n == 2 && E(0, 0)->st[1] == 8,
              "Maus: Akkordton d'' fehlt (n=%d)", E(0, 0)->n);
        /* untere Zeile: oberste Linie im Bassschluessel = a */
        LockAll();
        top = sys[0].sy[1];
        x = DOC_M + (col[nCol - 1].x + sp * 3) / UPP;
        UnlockAll();
        NScoreClass_MSG_META_START_SELECT(x, PageTop(0) + top / UPP, 0, &r);
        CHECK(stN[1] == 1 && E(1, 0)->st[0] == -2, "Maus: a in der Bass-Zeile fehlt (%d)", stN[1]);
    }
    sMouse = MM_POINTER;
    /* Loeschen und Rueckgaengig */
    ctl(VC_PREVIOUS, 0);
    ctl(VC_HOME, 0);
    ctl(VC_DEL, 0);
    CHECK(stN[0] == 0, "Entf: Note nicht geloescht");
    NContentClass_MSG_NC_UNDO();
    CHECK(stN[0] == 1 && E(0, 0)->n == 2, "Rueckgaengig nach Entf");
    snap("07-maus", 0, 1.5, TRUE);

    NProcessClass_MSG_GEN_PROCESS_CLOSE_APPLICATION();
    printf("%s (%d Fehler)\n", fails ? "FEHLER" : "alles gut", fails);
    return fails != 0;
}
