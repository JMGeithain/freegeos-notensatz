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
    fprintf(LOG, "SIZE %d %d\n", (int) (PgWPt() * z), (int) (PgHPt() * z));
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

/* Partitur als Text (fuer Vergleiche beim MIDI-Import) */
static void
DumpScore(char *b, size_t max)
{
    word s, e, j;
    size_t n = 0;
    const NEvent *p;

    n += snprintf(b + n, max - n, "T%d K%d %d/%d A%d N%d P%d G%d F%d [%s|%s|%s] ", hdr.tempo, hdr.key,
                  hdr.tsNum, hdr.tsDen, hdr.pickup, hdr.nStaff, hdr.preset, hdr.size, hdr.pageFmt,
                  hdr.title, hdr.composer, htx.rights);
    for (s = 0; s < hdr.nStaff && n < max - 200; s++) {
        n += snprintf(b + n, max - n, "\n S%d c%d: ", s, hdr.clef[s]);
        p = (const NEvent *) MemLock(stH[s]);
        for (e = 0; e < stN[s] && n < max - 100; e++, p++) {
            n += snprintf(b + n, max - n, "%d%s%s%s", p->dur, (p->fl & EF_DOT) ? "." : "",
                          (p->fl & EF_REST) ? "r" : "", (p->fl & EF_TIE) ? "~" : "");
            for (j = 0; j < p->n; j++) n += snprintf(b + n, max - n, ",%d%+d", p->st[j], p->al[j]);
            n += snprintf(b + n, max - n, " ");
        }
        MemUnlock(stH[s]);
        if (lyrLen[s]) {
            char *l = (char *) MemLock(lyrH[s]);
            n += snprintf(b + n, max - n, " L:%.*s", (int) (lyrLen[s] < 300 ? lyrLen[s] : 300), l);
            MemUnlock(lyrH[s]);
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
    sPreview = 0;
    mockMove = getenv("NS_MOVE") != 0;
    if (getenv("NS_SNAP")) {            /* Dokument-Inhalt laden (Fehlersuche) */
        FILE *f = fopen(getenv("NS_SNAP"), "rb");
        MemHandle h = MemAlloc(65000, 0, 0);
        long n = fread(MemLock(h), 1, 65000, f);
        MemUnlock(h);
        fclose(f);
        printf("geladen %ld Byte: %d\n", n, NContentClass_MSG_NC_DOC_UNPACK(h));
        printf("Zeilen %d, Ereignisse %d %d, Grafik %d, Systeme %d, Seiten %d\n",
               hdr.nStaff, stN[0], hdr.nStaff > 1 ? stN[1] : 0, gN, nSys, nPages);
        snap("99-dok", 0, 1.0, TRUE);
        snapScreen("99-dok-schirm");
        return 0;
    }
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

    /* ---------- 7. Liedtext: zwei Strophen, Kopfzeilen, Rechte ---------- */
    newScore(PR_TREBLE, 0, 4, 4, 0, "Alle meine Entchen", "Melodie: Volkslied");
    strcpy(htx.subtitle, "Kinderlied");
    strcpy(htx.lyricist, "Text: volkst\237mlich");
    strcpy(htx.rights, "Gemeinfrei - Satz: Notensatz f\237r FreeGEOS");
    type("4cdef2gg|4aaaa1g|4aaaa1g|4ffff2ee|4dddd1c");
    {
        static const char t[] =
            "Al-le mei-ne Ent-chen schwim-men auf dem See, schwim-men auf dem See,"
            " K\232pf-chen in das Was-ser, Schw\212nz-chen in die H\232h.\r"
            "Al-le mei-ne T\212ub-chen sit-zen auf dem Dach, sit-zen auf dem Dach,"
            " flie-gen durch die L\237f-te, ma-chen gro-\247en Krach.\r\r";
        sword h0;
        LockAll();
        h0 = sys[0].yBot - sys[0].yTop;
        UnlockAll();
        CHECK(LyrSet(0, t, strlen(t)), "Liedtext: LyrSet fehlgeschlagen");
        Changed(TRUE);
        LockAll();
        CHECK(nVerse[0] == 2, "Liedtext: %d Strophen statt 2", nVerse[0]);
        CHECK(sys[0].yBot - sys[0].yTop > h0 + 2 * LyrLineH(),
              "Liedtext: kein Platz unter den Noten (%d -> %d)", h0, sys[0].yBot - sys[0].yTop);
        CHECK(sys[0].ly[0] > sys[0].sy[0] + sp * 4, "Liedtext: Lage falsch");
        /* keine zwei Silben einer Strophe ueberlappen (Schaetzbreite) */
        {
            word v, e, len, i, ov = 0;
            byte sf;
            const char *lp, *sy;
            for (v = 0; v < 2; v++) {
                sword px = -32000;
                word psys = 0xffff;
                lp = VerseStart(0, v);
                for (e = 0; e < stN[0]; e++) {
                    sword x, w;
                    if (!LyrSlot(0, e)) continue;
                    sy = NextSyl(&lp, &len, &sf);
                    if (!sy || (sf & SY_SKIP)) continue;
                    for (i = 0; i < nSys && !(ON(0, e) >= sys[i].t0 && ON(0, e) < sys[i].t1); i++) ;
                    x = ColX(i, ON(0, e));
                    w = SylW(sy, len, LyrPt());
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
        CHECK(lyrLen[0] == 0 && !htx.rights[0], "Neu: Liedtext/Kopf nicht geleert");
        fh = FileOpen("ENTCHENT.NOT", 0);
        CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK, "Liedtext: Laden fehlgeschlagen");
        FileClose(fh, 0);
        LockAll();
        CHECK(lyrLen[0] == strlen(t) && !memcmp(lyr[0], t, strlen(t)), "Liedtext: geladen anders");
        UnlockAll();
        CHECK(!strcmp(htx.lyricist, "Text: volkst\237mlich") && !strcmp(htx.subtitle, "Kinderlied"),
              "Kopfzeilen: geladen anders");
        /* alte Datei (NOTSATZ1) laesst sich noch lesen */
        fh = FileCreate("ALT.NOT", 0, 0);
        FileWrite(fh, NOT_MAGIC1, 8, FALSE);
        FileWrite(fh, &hdr, sizeof hdr, FALSE);
        { word n = stN[0]; FileWrite(fh, &n, 2, FALSE); FileWrite(fh, E(0, 0), n * sizeof(NEvent), FALSE); }
        FileClose(fh, 0);
        fh = FileOpen("ALT.NOT", 0);
        CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK && stN[0] == 27 && lyrLen[0] == 0
              && !htx.subtitle[0], "Alte Datei (NOTSATZ1) nicht gelesen");
        FileClose(fh, 0);
    }

    /* ---------- 8. Choral mit Text, Haltebogen und Melisma ---------- */
    newScore(PR_CHOIR, -1, 3, 4, 0, "Lobe den Herren", "Melodie: Stralsund 1665");
    strcpy(htx.lyricist, "Text: Joachim Neander 1680");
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
        LyrSet(0, s1, strlen(s1));
        LyrSet(3, s4, strlen(s4));
        Changed(TRUE);
        LockAll();
        CHECK(nVerse[0] == 3 && nVerse[3] == 1 && nVerse[1] == 0, "Choral: Strophen %d %d %d",
              nVerse[0], nVerse[1], nVerse[3]);
        CHECK(sys[0].sy[1] - sys[0].sy[0] > sp * 4 + 3 * LyrLineH(),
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
        y0 = sys[0].yTop;
        UnlockAll();
        NContentClass_MSG_NC_SET_MOUSE(MM_TEXT);
        LockAll();
        CHECK(sys[0].yTop > y0, "Text-Werkzeug: kein Platz fuer die Kopfzeilen (Platzhalter)");
        /* unter die erste Note klicken */
        x = DOC_M + ColX(0, ON(0, 0)) / UPP;
        y = PageTop(0) + (sys[0].ly[0] + LyrLineH() / 2) / UPP;
        UnlockAll();
        NScoreClass_MSG_META_START_SELECT(x, y, 0, &r);
        CHECK(txEdit && txEl == TE_LYRICS && lyS == 0 && lyV == 0 && lyK == 0,
              "Text-Werkzeug: Klick unter die Note setzt keine Schreibmarke (%d %d %d)", txEdit, lyV, lyK);
        keys("Al-le mei-ne Ent-chen schwim-mxn");
        ctl(VC_BACKSPACE, 0); ctl(VC_BACKSPACE, 0);
        keys("en");
        LockAll();
        CHECK(lyrLen[0] && !strcmp(lyr[0], "Al-le mei-ne Ent-chen schwim-men"),
              "Text-Werkzeug: Strophe 1 = \"%s\"", lyr[0] ? lyr[0] : "");
        UnlockAll();
        CHECK(lyK == 7, "Text-Werkzeug: Schreibmarke an Silbe %d statt 8", lyK + 1);
        ctl(VC_DOWN, 0); ctl(VC_HOME, 0);
        keys("Al-le mei-ne _ chen");
        LockAll();
        CHECK(!strcmp(lyr[0], "Al-le mei-ne Ent-chen schwim-men\rAl-le mei-ne _ chen"),
              "Text-Werkzeug: Strophe 2 = \"%s\"", lyr[0]);
        CHECK(nVerse[0] == 2, "Text-Werkzeug: %d Strophen", nVerse[0]);
        UnlockAll();
        /* Entf nimmt Silbe 5 heraus, Einfg setzt eine leere davor */
        ctl(VC_LEFT, 0);                        /* auf "_" (Silbe 5) */
        ctl(VC_DEL, 0);
        LockAll();
        CHECK(!strcmp(lyr[0], "Al-le mei-ne Ent-chen schwim-men\rAl-le mei-ne chen"),
              "Entf: \"%s\"", lyr[0]);
        UnlockAll();
        ctl(VC_INS, 0);
        LockAll();
        CHECK(!strcmp(lyr[0], "Al-le mei-ne Ent-chen schwim-men\rAl-le mei-ne _ chen"),
              "Einfg: \"%s\"", lyr[0]);
        UnlockAll();
        snap("10-textwerkzeug", 0, 1.5, TRUE);
        /* Rueckgaengig: Strophe 2 (seit dem Wechsel der Strophe) weg */
        NContentClass_MSG_NC_UNDO();
        LockAll();
        CHECK(!strcmp(lyr[0], "Al-le mei-ne Ent-chen schwim-men"), "Rueckgaengig Text: \"%s\"", lyr[0]);
        UnlockAll();
        NContentClass_MSG_NC_REDO();            /* und wieder her */
        LockAll();
        CHECK(VerseCount(0) == 2, "Wiederherstellen Text");
        UnlockAll();
        ctl(VC_ESCAPE, 0);
        CHECK(!txEdit, "Esc beendet die Texteingabe nicht");

        /* Kopfzeilen: auf den Platzhalter "Titel" klicken */
        TitleRows(&yT, &yS, &yN, &yM);
        NScoreClass_MSG_META_START_SELECT(DOC_M + PG_W / 2 / UPP,
                                          PageTop(0) + (yT - 5 * UPP) / UPP, 0, &r);
        CHECK(txEdit && txEl == TE_TITLE, "Klick auf den Titel (%d %d)", txEdit, txEl);
        keys("Alle meine Entchen");
        ctl(VC_TAB, 0);
        keys("Kinderlied");
        ctl(VC_DOWN, 0);
        keys("Text: volkst\237mlich");
        ctl(VC_HOME, 0); ctl(VC_DEL, 0); keys("T");
        ctl(VC_ESCAPE, 0);
        CHECK(!strcmp(hdr.title, "Alle meine Entchen") && !strcmp(htx.subtitle, "Kinderlied")
              && !strcmp(htx.lyricist, "Text: volkst\237mlich"),
              "Kopfzeilen: \"%s\" \"%s\" \"%s\"", hdr.title, htx.subtitle, htx.lyricist);
        TitleRows(&yT, &yS, &yN, &yM);
        NScoreClass_MSG_META_START_SELECT(DOC_M + (PG_W - MG_R) / UPP - 10,
                                          PageTop(0) + (yN - 4 * UPP) / UPP, 0, &r);
        CHECK(txEdit && txEl == TE_COMPOSER, "Klick rechts: Komponist (%d)", txEl);
        keys("Melodie: Volkslied");
        /* Schrift-Menues fuer den Komponisten: 14 Punkt, kursiv */
        NContentClass_MSG_VIS_TEXT_SET_POINT_SIZE(WW(14), 0, 0);
        NContentClass_MSG_VIS_TEXT_SET_TEXT_STYLE(0, 0, 0xff, TS_ITALIC, 0, 0);
        CHECK(htx.fmt[TE_COMPOSER].size == 14 && htx.fmt[TE_COMPOSER].style == TS_ITALIC
              && htx.fmt[TE_COMPOSER].fid == FID_DTC_URW_ROMAN, "Schrift Komponist");
        /* Titel: Groesse 24 - fett bleibt */
        TxSetEl(TE_TITLE);
        NContentClass_MSG_VIS_TEXT_SET_POINT_SIZE(WW(24), 0, 0);
        CHECK(htx.fmt[TE_TITLE].style == TS_BOLD && ElPt(TE_TITLE) == 24, "Titel 24 fett");
        CHECK(mockNP.NPSC_pointSize == MakeWWFixed(24) && mockNS.NTSC_styles == TS_BOLD,
              "Meldung an Groesse/Stil-Steuerung (%ld)", (long) (mockNP.NPSC_pointSize >> 16));
        /* Stil-Steuerung: kursiv dazu, dann fett weg */
        NContentClass_MSG_VIS_TEXT_SET_TEXT_STYLE(0, 0, 0, TS_ITALIC, 0, 0);
        NContentClass_MSG_VIS_TEXT_SET_TEXT_STYLE(0, 0, TS_BOLD, 0, 0, 0);
        CHECK(htx.fmt[TE_TITLE].style == TS_ITALIC, "Stil-Bits setzen/loeschen (%d)", htx.fmt[TE_TITLE].style);
        NContentClass_MSG_VIS_TEXT_SET_TEXT_STYLE(0, 0, TS_ITALIC, TS_BOLD, 0, 0);
        /* Liedtext in URW Sans (Eintrag 2 der Liste) */
        TxSetEl(TE_LYRICS);
        NContentClass_MSG_VIS_TEXT_SET_FONT_ID(FID_DTC_URW_SANS, 0, 0);
        CHECK(htx.fmt[TE_LYRICS].fid == FID_DTC_URW_SANS && mockNF.NFC_fontID == FID_DTC_URW_SANS,
              "Liedtext URW Sans");
        ctl(VC_ESCAPE, 0);
        /* Rechte unten anklicken */
        NScoreClass_MSG_META_START_SELECT(DOC_M + PG_W / 2 / UPP,
                                          PageTop(0) + (RIGHTS_Y - 3 * UPP) / UPP, 0, &r);
        CHECK(txEdit && txEl == TE_RIGHTS, "Klick auf die Rechte (%d)", txEl);
        keys("gemeinfrei");
        snap("11-kopfzeilen", 0, 1.5, TRUE);
        NContentClass_MSG_NC_SET_MOUSE(MM_POINTER);
        CHECK(!txEdit, "Zeiger: Schreibmarke bleibt");
        snap("12-text-druck", 0, 1.5, FALSE);
        /* speichern und laden: Schriften bleiben */
        fh = FileCreate("TEXT.NOT", 0, 0);
        CHECK(NContentClass_MSG_NC_WRITE_FILE(fh), "Text: Speichern");
        FileClose(fh, 0);
        NContentClass_MSG_NC_NEW();
        fh = FileOpen("TEXT.NOT", 0);
        CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK && htx.fmt[TE_COMPOSER].size == 14
              && htx.fmt[TE_LYRICS].fid == FID_DTC_URW_SANS && !strcmp(htx.rights, "gemeinfrei"),
              "Text: Schriften nach dem Laden anders");
        FileClose(fh, 0);
    }

    /* ---------- 10. Rueckgaengig in vielen Schritten, Wiederholen ---------- */
    newScore(PR_TREBLE, 0, 4, 4, 0, "Undo", "");
    UndoClear();
    type("4cdefgahc");
    CHECK(stN[0] == 8 && undoN == 8, "Undo: %d Noten, %d Schritte", stN[0], undoN);
    for (e = 0; e < 5; e++) NContentClass_MSG_NC_UNDO();
    CHECK(stN[0] == 3 && undoN == 3 && redoN == 5, "Undo 5x: %d Noten (%d/%d)", stN[0], undoN, redoN);
    NContentClass_MSG_NC_REDO();
    NContentClass_MSG_NC_REDO();
    CHECK(stN[0] == 5 && E(0, 4)->st[0] == 4 && curPos == 5, "Redo 2x: %d Noten, Cursor %d", stN[0], curPos);
    type("4e");                             /* neue Aenderung: Wiederholen verfaellt */
    CHECK(redoN == 0 && stN[0] == 6, "Nach Aenderung: Redo %d", redoN);
    strcpy(hdr.title, "X");
    NContentClass_MSG_NC_PROPS_APPLY();     /* Dialog-OK ist auch ein Schritt */
    for (e = 0; e < 60; e++) type("4c");
    CHECK(undoN == UNDO_MAX, "Undo: %d Schritte statt hoechstens %d", undoN, UNDO_MAX);
    for (e = 0; e < 70; e++) NContentClass_MSG_NC_UNDO();
    CHECK(stN[0] == 66 - UNDO_MAX, "Undo bis zum Anfang: %d Noten", stN[0]);

    /* ---------- 11. GEOS-Dokument: speichern, schliessen, oeffnen, importieren ---------- */
    {
        word n0;
        char t0[64];
        curDoc = (optr) "D1";
        mockDirty = 0;
        newScore(PR_TREBLE, 0, 4, 4, 0, "Dokument", "Komponist");
        type("4cdefg");
        LyrSet(0, "eins zwei drei", 14);
        strcpy(htx.rights, "Rechte");
        Changed(TRUE);
        CHECK(mockDirty == 1 && scoreDirty, "Dokument: als geaendert gemeldet %d", mockDirty);
        n0 = stN[0];
        strcpy(t0, hdr.title);
        NProcessClass_MSG_META_DOC_OUTPUT_WRITE_CACHED_DATA_TO_FILE(curDoc, 1);
        CHECK(mockVMMap && !scoreDirty, "Dokument: nicht gespeichert");
        NProcessClass_MSG_META_DOC_OUTPUT_DETACH_UI_FROM_DOCUMENT(curDoc, 1);
        CHECK(!curDoc && stN[0] == 0, "Dokument schliessen");
        NProcessClass_MSG_META_DOC_OUTPUT_ATTACH_UI_TO_DOCUMENT((optr) "D1", 1);
        LockAll();
        CHECK(curDoc && stN[0] == n0 && !strcmp(hdr.title, t0) && !strcmp(htx.rights, "Rechte")
              && lyr[0] && !strcmp(lyr[0], "eins zwei drei") && !undoN && !scoreDirty,
              "Dokument oeffnen: Partitur anders (%d Noten)", stN[0]);
        UnlockAll();
        /* neues Dokument */
        mockVMMap = 0;
        CHECK(!NProcessClass_MSG_META_DOC_OUTPUT_INITIALIZE_DOCUMENT_FILE((optr) "D2", 2) && mockVMMap,
              "Neues Dokument: Map fehlt");
        NProcessClass_MSG_META_DOC_OUTPUT_ATTACH_UI_TO_DOCUMENT((optr) "D2", 2);
        CHECK(stN[0] == 0 && !hdr.title[0], "Neues Dokument nicht leer");
        /* *.NOT importieren, Rueckgaengig */
        fh = FileOpen("ENTCHENT.NOT", 0);
        CHECK(NContentClass_MSG_NC_IMPORT_FILE(fh) == FERR_OK && stN[0] == 27 && scoreDirty,
              "Import: %d Noten", stN[0]);
        FileClose(fh, 0);
        NContentClass_MSG_NC_UNDO();
        CHECK(stN[0] == 0, "Import rueckgaengig");
        fh = FileOpen("ENTCHEN.MID", 0);
        CHECK(NContentClass_MSG_NC_IMPORT_FILE(fh) == FERR_FORMAT && stN[0] == 0,
              "Import einer falschen Datei");
        FileClose(fh, 0);
        curDoc = 0;
    }

    /* ---------- 12. Grafik wie in GeoDraw ---------- */
    {
        MouseReturnParams r;
        sword X0 = DOC_M, Y0 = (sword) PageTop(0);    /* Seite 1 links oben (Punkte) */
        word  n0;
        newScore(PR_TREBLE, 0, 4, 4, 0, "Grafik", "");
        type("4cdef2gg|4aaaa1g");
        UndoClear();
#define DRAG(x1, y1, x2, y2) do { \
            NScoreClass_MSG_META_START_SELECT(X0 + (x1), Y0 + (y1), 0, &r); \
            NScoreClass_MSG_META_PTR(X0 + ((x1) + (x2)) / 2, Y0 + ((y1) + (y2)) / 2, 0, &r); \
            NScoreClass_MSG_META_PTR(X0 + (x2), Y0 + (y2), 0, &r); \
            NScoreClass_MSG_META_END_SELECT(X0 + (x2), Y0 + (y2), 0, &r); } while (0)
        /* Rechteck, gelb gefuellt, hinter die Noten */
        NContentClass_MSG_NC_SET_MOUSE(MM_G_RECT);
        DRAG(60, 150, 300, 230);
        CHECK(gN == 1 && undoN == 1, "Grafik: Rechteck nicht angelegt (%d)", gN);
        GfxLockAll();
        CHECK(gob[0].type == GO_RECT && gob[0].x1 == 60 * UPP && gob[0].y2 == 230 * UPP &&
              (gob[0].flags & GF_SEL), "Grafik: Rechteck falsch (%d %d)", gob[0].x1, gob[0].y2);
        GfxUnlockAll();
        NContentClass_MSG_NC_G_FILLCOL(C_YELLOW);
        NContentClass_MSG_NC_G_BEHIND();
        GfxLockAll();
        CHECK(gob[0].fillCol == C_YELLOW && (gob[0].flags & GF_BACK), "Grafik: Fuellung/hinten");
        GfxUnlockAll();
        /* Ellipse gestrichelt, rot, 2 Punkt */
        NContentClass_MSG_NC_SET_MOUSE(MM_G_ELLIPSE);
        NContentClass_MSG_NC_G_DASH(GD_DASH);
        NContentClass_MSG_NC_G_LINECOL(C_RED);
        NContentClass_MSG_NC_G_LINEW(8);
        NContentClass_MSG_NC_G_FILLCOL(FILL_NONE);
        DRAG(340, 140, 520, 240);
        /* Pfeil mit beiden Spitzen, Linie gepunktet */
        NContentClass_MSG_NC_SET_MOUSE(MM_G_ARROW);
        NContentClass_MSG_NC_G_DASH(GD_SOLID);
        NContentClass_MSG_NC_G_LINECOL(C_BLUE);
        NContentClass_MSG_NC_G_LINEW(4);
        NContentClass_MSG_NC_G_ARROWS(GF_ARR_END | GF_ARR_START);
        DRAG(80, 300, 500, 330);
        NContentClass_MSG_NC_SET_MOUSE(MM_G_LINE);
        NContentClass_MSG_NC_G_DASH(GD_DOT);
        DRAG(80, 350, 500, 350);
        /* abgerundetes Rechteck, gruen, Raster 50 % */
        NContentClass_MSG_NC_SET_MOUSE(MM_G_RRECT);
        NContentClass_MSG_NC_G_DASH(GD_SOLID);
        NContentClass_MSG_NC_G_LINECOL(C_BLACK);
        NContentClass_MSG_NC_G_FILLCOL(C_LIGHT_GREEN);
        NContentClass_MSG_NC_G_PAT(2);
        DRAG(60, 380, 260, 460);
        /* Vieleck: drei Klicks, Doppelklick */
        NContentClass_MSG_NC_SET_MOUSE(MM_G_POLY);
        NContentClass_MSG_NC_G_FILLCOL(C_LIGHT_BLUE);
        NContentClass_MSG_NC_G_PAT(0);
        NScoreClass_MSG_META_START_SELECT(X0 + 320, Y0 + 460, 0, &r);
        NScoreClass_MSG_META_START_SELECT(X0 + 400, Y0 + 380, 0, &r);
        NScoreClass_MSG_META_START_SELECT(X0 + 480, Y0 + 460, 0, &r);
        NScoreClass_MSG_META_START_SELECT(X0 + 400, Y0 + 500, BI_DOUBLE_PRESS, &r);
        CHECK(gN == 6, "Grafik: Vieleck fehlt (%d Objekte)", gN);
        GfxLockAll();
        CHECK(gob[5].type == GO_POLY && gob[5].dLen == 4 * sizeof(Point) &&
              gob[5].y1 == 380 * UPP && gob[5].y2 == 500 * UPP, "Grafik: Vieleck falsch");
        GfxUnlockAll();
        /* Textrahmen: aufziehen, zwei Zeilen tippen, Esc */
        NContentClass_MSG_NC_SET_MOUSE(MM_G_FRAME);
        DRAG(300, 540, 520, 560);
        CHECK(gEdit == 6, "Textrahmen: keine Schreibmarke (%d)", gEdit);
        keys("Widmung:");
        ctl(VC_ENTER, 0);
        keys("f\237r Anna");
        TxSetEl(TE_GOBJ);
        NContentClass_MSG_VIS_TEXT_SET_POINT_SIZE(WW(16), 0, 0);
        NContentClass_MSG_VIS_TEXT_SET_TEXT_STYLE(0, 0, 0xff, TS_ITALIC, 0, 0);
        GfxLockAll();
        CHECK(gob[6].type == GO_TEXT && gob[6].dLen == 17 && !memcmp(gdat + gob[6].dOfs, "Widmung:\rf\237r Anna", 17)
              && gob[6].tf.size == 16 && gob[6].tf.style == TS_ITALIC,
              "Textrahmen: Text/Schrift falsch (%d)", gob[6].dLen);
        CHECK(gob[6].y2 - gob[6].y1 > 16 * UPP * 2, "Textrahmen waechst nicht mit");
        GfxUnlockAll();
        ctl(VC_ESCAPE, 0);
        CHECK(gEdit == 0xffff, "Esc beendet den Textrahmen nicht");
        snap("13-grafik", 0, 1.5, TRUE);

        /* Zeiger: Ellipse anklicken (Umriss) und verschieben */
        NContentClass_MSG_NC_SET_MOUSE(MM_POINTER);
        GfxSelNone();
        DRAG(340, 190, 360, 210);
        GfxLockAll();
        CHECK((gob[1].flags & GF_SEL) && gob[1].x1 == 360 * UPP && gob[1].y1 == 160 * UPP,
              "Zeiger: Ellipse nicht verschoben (%d %d)", gob[1].x1 / UPP, gob[1].y1 / UPP);
        GfxUnlockAll();
        /* Griff rechts unten ziehen: groesser */
        DRAG(540, 260, 580, 280);
        GfxLockAll();
        CHECK(gob[1].x2 == 580 * UPP && gob[1].y2 == 280 * UPP, "Griff: Groesse (%d %d)",
              gob[1].x2 / UPP, gob[1].y2 / UPP);
        GfxUnlockAll();
        /* Pfeile schieben, Rueckgaengig */
        n0 = undoN;
        ctl(VC_RIGHT, 1);
        GfxLockAll();
        CHECK(gob[1].x1 == 370 * UPP, "Pfeil rechts: %d", gob[1].x1 / UPP);
        GfxUnlockAll();
        NContentClass_MSG_NC_UNDO();
        GfxLockAll();
        CHECK(gob[1].x1 == 360 * UPP && undoN == n0, "Rueckgaengig Grafik");
        GfxUnlockAll();
        /* Umschalt+Klick: Rechteck (hinten, gefuellt) dazu; links ausrichten */
        NScoreClass_MSG_META_START_SELECT(X0 + 100, Y0 + 200, UIFA_EXTEND << 8, &r);
        NScoreClass_MSG_META_END_SELECT(X0 + 100, Y0 + 200, 0, &r);
        CHECK(GfxSelCount() == 2, "Umschalt+Klick: %d markiert", GfxSelCount());
        NContentClass_MSG_NC_G_AL_LEFT();
        GfxLockAll();
        CHECK(gob[1].x1 == 60 * UPP && gob[0].x1 == 60 * UPP, "Links ausrichten (%d)", gob[1].x1 / UPP);
        GfxUnlockAll();
        /* gruppieren: Klick auf eins markiert beide; duplizieren; ganz nach vorn */
        NContentClass_MSG_NC_G_GROUP();
        GfxSelNone();
        NScoreClass_MSG_META_START_SELECT(X0 + 100, Y0 + 200, 0, &r);
        NScoreClass_MSG_META_END_SELECT(X0 + 100, Y0 + 200, 0, &r);
        CHECK(GfxSelCount() == 2, "Gruppe: %d markiert", GfxSelCount());
        NContentClass_MSG_NC_G_DUP();
        CHECK(gN == 9 && GfxSelCount() == 2, "Duplizieren: %d Objekte", gN);
        NContentClass_MSG_NC_G_TOBACK();
        GfxLockAll();
        CHECK(gob[0].flags & GF_SEL, "Ganz nach hinten");
        GfxUnlockAll();
        NContentClass_MSG_NC_G_DEL();
        CHECK(gN == 7, "Loeschen: %d Objekte", gN);
        snap("14-grafik-druck", 0, 1.5, FALSE);
        /* speichern (Dokument) und laden */
        curDoc = (optr) "D3";
        NProcessClass_MSG_META_DOC_OUTPUT_WRITE_CACHED_DATA_TO_FILE(curDoc, 3);
        NContentClass_MSG_NC_NEW();
        CHECK(gN == 0, "Neu: Grafik bleibt");
        NProcessClass_MSG_META_DOC_OUTPUT_ATTACH_UI_TO_DOCUMENT((optr) "D3", 3);
        GfxLockAll();
        CHECK(gN == 7 && gob[6].type == GO_TEXT && gob[6].tf.size == 16 &&
              !memcmp(gdat + gob[6].dOfs, "Widmung:", 8), "Grafik nach dem Laden anders (%d)", gN);
        GfxUnlockAll();
        /* Map zeigt auf einen freien Block (Datei "Wenn es droehnt"):
         * Laden findet die Partitur trotzdem und repariert die Map */
        {
            VMBlockHandle good = mockVMMap, bad = VMAlloc(3, 16, 0);
            word n0 = gN;
            word h;
            for (h = 0x2c; h < 1023; h += 12)      /* nur diese "Datei" */
                if (mockIsVM[h] && h != good && h != bad) VMFree(3, h);
            VMFree(3, bad);
            mockVMMap = bad;
            NContentClass_MSG_NC_NEW();
            NProcessClass_MSG_META_DOC_OUTPUT_ATTACH_UI_TO_DOCUMENT((optr) "D3", 3);
            CHECK(gN == n0 && mockVMMap == good, "Kaputte Map: Partitur nicht gefunden (%d, Map %d)", gN, mockVMMap);
            /* Speichern behaelt den Block (nur Groesse) */
            NContentClass_MSG_NC_G_DEL();
            NProcessClass_MSG_META_DOC_OUTPUT_WRITE_CACHED_DATA_TO_FILE(curDoc, 3);
            CHECK(mockVMMap == good, "Speichern legt neuen Block an");
        }
        curDoc = 0;

        /* ---- 13: Zwischenablage (Strg+X/C/V ueber die Bearbeiten-Steuerung) ---- */
        printf("13: Zwischenablage\n");
        /* Grafik: eins markieren, kopieren, einfuegen */
        GfxSelNone();
        GfxSelect(6, FALSE);
        mockSelCount = 0;
        NContentClass_MSG_META_CLIPBOARD_COPY();
        CHECK(mockClipKind == 2 && mockSel.NSSC_pasteable && mockSel.NSSC_clipboardableSelection
              && mockSelCount > 0, "Kopieren Grafik / Meldung");
        NContentClass_MSG_META_CLIPBOARD_PASTE();
        GfxLockAll();
        CHECK(gN == 8 && gob[7].type == GO_TEXT && (gob[7].flags & GF_SEL) && gob[7].dLen == 17 &&
              !memcmp(gdat + gob[7].dOfs, "Widmung:\rf\237r Anna", 17), "Einfuegen Grafik (%d)", gN);
        GfxUnlockAll();
        CHECK(GfxSelCount() == 1, "Eingefuegtes nicht markiert");
        NContentClass_MSG_NC_UNDO();
        CHECK(gN == 7, "Rueckgaengig Einfuegen (%d)", gN);
        /* Ausschneiden: weg und wieder da */
        GfxSelNone();
        GfxSelect(0, FALSE);            /* gehoert zur Gruppe: beide */
        CHECK(GfxSelCount() == 2, "Gruppe markiert (%d)", GfxSelCount());
        NContentClass_MSG_META_CLIPBOARD_CUT();
        CHECK(gN == 5, "Ausschneiden Grafik (%d)", gN);
        NContentClass_MSG_META_CLIPBOARD_PASTE();
        CHECK(gN == 7, "Einfuegen nach Ausschneiden (%d)", gN);
        /* Alles markieren, Loeschen */
        NContentClass_MSG_META_SELECT_ALL();
        CHECK(GfxSelCount() == 7, "Alles markieren (%d)", GfxSelCount());
        NContentClass_MSG_NC_UNDO();
        NContentClass_MSG_NC_UNDO();
        /* Kopfzeile Titel: kopieren, ausschneiden, zweimal einfuegen */
        NContentClass_MSG_NC_SET_MOUSE(MM_TEXT);
        {
            sword yT, yS, yN, yM;
            char  was[64];
            TitleRows(&yT, &yS, &yN, &yM);
            NScoreClass_MSG_META_START_SELECT(DOC_M + PG_W / 2 / UPP,
                                              PageTop(0) + (yT - 5 * UPP) / UPP, 0, &r);
            CHECK(txEdit && txEl == TE_TITLE, "Zwischenablage: Titel nicht aktiv (%d)", txEl);
            strcpy(was, hdr.title);
            CHECK(was[0], "Titel leer");
            NContentClass_MSG_META_CLIPBOARD_COPY();
            CHECK(mockClipKind == 1 && mockClipLen == strlen(was) && !memcmp(mockClipText, was, mockClipLen),
                  "Titel kopieren");
            CHECK(mockSel.NSSC_selectionType == SDT_TEXT, "Meldung: Text");
            NContentClass_MSG_META_CLIPBOARD_CUT();
            CHECK(!hdr.title[0], "Titel ausschneiden");
            NContentClass_MSG_META_CLIPBOARD_PASTE();
            keys(" - ");
            NContentClass_MSG_META_CLIPBOARD_PASTE();
            CHECK(strlen(hdr.title) == 2 * strlen(was) + 3 && !strncmp(hdr.title, was, strlen(was)),
                  "Titel einfuegen: \"%s\"", hdr.title);
            NContentClass_MSG_NC_UNDO();
            CHECK(!strcmp(hdr.title, was), "Rueckgaengig Titel: \"%s\"", hdr.title);
            ctl(VC_ESCAPE, 0);
        }
        /* Text ohne Schreibmarke: wird ein Textrahmen */
        NContentClass_MSG_NC_SET_MOUSE(MM_POINTER);
        GfxSelNone();
        mock_clip_set("Fine", 4);
        mockClipKind = 1;
        NContentClass_MSG_META_CLIPBOARD_PASTE();
        GfxLockAll();
        CHECK(gN == 8 && gob[7].type == GO_TEXT && gob[7].dLen == 4 && !memcmp(gdat + gob[7].dOfs, "Fine", 4),
              "Text als Textrahmen (%d)", gN);
        GfxUnlockAll();
        /* Liedtext: eingefuegt wie getippt (Silben verteilen sich) */
        NContentClass_MSG_NC_SET_MOUSE(MM_TEXT);
        {
            sword x, y;
            char  v[200];
            LockAll();
            x = DOC_M + ColX(0, ON(0, 0)) / UPP;
            y = PageTop(0) + (sys[0].ly[0] + LyrLineH() / 2) / UPP;
            UnlockAll();
            NScoreClass_MSG_META_START_SELECT(x, y, 0, &r);
            CHECK(txEdit && txEl == TE_LYRICS, "Liedtext-Schreibmarke");
            mock_clip_set("Hal-lo Welt", 11);
            mockClipKind = 1;
            NContentClass_MSG_META_CLIPBOARD_PASTE();
            VerseText(0, lyV, v, sizeof v);
            CHECK(strstr(v, "Hal") && strstr(v, "lo") && strstr(v, "Welt"), "Liedtext einfuegen: \"%s\"", v);
            NContentClass_MSG_META_CLIPBOARD_COPY();
            CHECK(mockClipKind == 1 && strstr(mockClipText, "Welt"), "Strophe kopieren");
            ctl(VC_ESCAPE, 0);
        }
        NContentClass_MSG_NC_SET_MOUSE(MM_POINTER);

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
                    hdr.size = 4;
                    hdr.pageFmt = (NPF > 1) ? 1 : 0;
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
            CHECK(err == FERR_OK && hdr.key == -1 && hdr.tsNum == 3 && hdr.tsDen == 4 &&
                  hdr.tempo == 120 && hdr.pickup == 2 && hdr.nStaff == 1 &&
                  !strcmp(hdr.title, "Testlied A") && !strcmp(htx.rights, "(c) 2026 Test"),
                  "A: Kopf");
            CHECK(strstr(a, "S0 c0: 2,0+0 2,3+0 2,4+0 2,5+0 1,6-1 2,5+0 2,4+0 3,3+0 3,4+0 2,5+0 1.,3+0 ") != NULL,
                  "A: Noten");
            l = (char *) MemLock(lyrH[0]);
            CHECK(lyrLen[0] && !strncmp(l, "Al-le mei-ne Ent-chen schwim-men auf dem See", lyrLen[0]),
                  "A: Liedtext \"%.*s\"", lyrLen[0], l);
            MemUnlock(lyrH[0]);
            snap("18-midi-a", 0, 1.0, FALSE);

            /* B: eine Klavierspur -> rechte und linke Hand */
            NContentClass_MSG_NC_NEW();
            err = ImportMid("MI_B.MID");
            DumpScore(a, sizeof(a));
            printf("  B: %s\n", a);
            CHECK(err == FERR_OK && hdr.nStaff == 2 && hdr.preset == PR_PIANO &&
                  hdr.clef[0] == CLEF_G && hdr.clef[1] == CLEF_F && hdr.tempo == 100 &&
                  stN[0] == 16 && stN[1] == 8, "B: Klavier geteilt");
            CHECK(strstr(a, "S1 c1: 1,-7+0,-3+0 1,-10+0 ") != NULL, "B: linke Hand Akkord");

            /* C: sechs Stimmen und Schlagzeug -> die 4 groessten */
            NContentClass_MSG_NC_NEW();
            err = ImportMid("MI_C.MID");
            DumpScore(a, sizeof(a));
            CHECK((err & 0xff) == FERR_OK && (err & MIW_PARTS) && hdr.nStaff == 4 &&
                  stN[0] >= 8 && strstr(a, ",0+0") && !strstr(a, ",-17"), "C: 4 Stimmen (err %x) %s", err, a);

            /* D: Karaoke */
            NContentClass_MSG_NC_NEW();
            err = ImportMid("MI_D.MID");
            l = (char *) MemLock(lyrH[0]);
            CHECK(err == FERR_OK && lyrLen[0] && !strncmp(l, "Kuk-kuck, kuk-kuck ruft's aus", lyrLen[0]),
                  "D: Karaoke-Text \"%.*s\"", lyrLen[0], l);
            MemUnlock(lyrH[0]);

            /* F: lang, Triolen, Legato, Pedal: darf nicht abstuerzen */
            NContentClass_MSG_NC_NEW();
            err = ImportMid("MI_F.MID");
            CHECK((err & 0xff) == FERR_OK && (err & MIW_LONG) && stN[0] <= MAXEV && stN[0] > 1000 &&
                  hdr.tsNum == 6 && hdr.tsDen == 8, "F: lange Datei (err %x, %d/%d Ereignisse)", err, stN[0],
                  hdr.nStaff > 1 ? stN[1] : 0);
            printf("  F: %d Notenzeilen, %d und %d Ereignisse, Auftakt %d\n", hdr.nStaff, stN[0],
                   hdr.nStaff > 1 ? stN[1] : 0, hdr.pickup);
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
        }

        /* ---- 14: GEOS-Farbsteuerungen (Flaeche, Linie: Farbe, Raster) ---- */
        printf("14: Farbsteuerungen\n");
        {
            ColorQuad q = { C_RED, CF_INDEX, 0, 0 };
            word k;
            GfxSelNone();
            k = GfxAdd(GO_RECT, 0, 100 * UPP, 600 * UPP, 200 * UPP, 660 * UPP);
            GfxSelect(k, FALSE);
            mockSelf.NAPI_line = FALSE;
            NAttrProxyClass_MSG_META_COLORED_OBJECT_SET_COLOR(q);
            GfxLockAll();
            CHECK(gob[k].fillCol == C_RED && FillMask(&gob[k]) == SDM_100 && IsFilled(&gob[k]),
                  "Flaechenfarbe rot (%d %d)", gob[k].fillCol, gob[k].fillPat);
            GfxUnlockAll();
            NAttrProxyClass_MSG_META_COLORED_OBJECT_SET_DRAW_MASK(SDM_37_5);
            GfxLockAll();
            CHECK(FillMask(&gob[k]) == SDM_37_5 && gob[k].fillCol == C_RED, "Raster 37,5 %%");
            GfxUnlockAll();
            mockSelf.NAPI_line = TRUE;
            q.CQ_redOrIndex = C_BLUE;
            NAttrProxyClass_MSG_META_COLORED_OBJECT_SET_COLOR(q);
            NAttrProxyClass_MSG_META_COLORED_OBJECT_SET_DRAW_MASK(SDM_50);
            GfxLockAll();
            CHECK(gob[k].lineCol == C_BLUE && LineMask(&gob[k]) == SDM_50, "Linie blau 50 %%");
            GfxUnlockAll();
            snap("15-farben", 0, 1.0, FALSE);
            /* speichern und laden: Raster bleiben */
            fh = FileCreate("FARBEN.NOT", 0, 0);
            CHECK(NContentClass_MSG_NC_WRITE_FILE(fh), "Farben: Speichern");
            FileClose(fh, 0);
            NContentClass_MSG_NC_NEW();
            fh = FileOpen("FARBEN.NOT", 0);
            CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK, "Farben: Laden");
            FileClose(fh, 0);
            GfxLockAll();
            k = gN - 1;
            CHECK(gN > 0 && FillMask(&gob[k]) == SDM_37_5 && gob[k].fillCol == C_RED &&
                  LineMask(&gob[k]) == SDM_50 && gob[k].lineCol == C_BLUE, "Farben nach dem Laden");
            GfxUnlockAll();
            /* Raster 0 %%: keine Flaeche, keine Linie */
            GfxSelNone();
            GfxSelect(k, FALSE);
            mockSelf.NAPI_line = FALSE;
            NAttrProxyClass_MSG_META_COLORED_OBJECT_SET_DRAW_MASK(SDM_0);
            mockSelf.NAPI_line = TRUE;
            NAttrProxyClass_MSG_META_COLORED_OBJECT_SET_DRAW_MASK(SDM_0);
            GfxLockAll();
            CHECK(!IsFilled(&gob[k]) && LineMask(&gob[k]) == SDM_0, "Raster 0 %% = unsichtbar");
            GfxUnlockAll();
        }
    }

    /* ---- 15: Seitenformate und kleine Notengroessen ---- */
    printf("15: Formate und Notengroessen\n");
    {
        static const word pw[NPF] = { 595, 842, 842, 1191 };
        static const word ph[NPF] = { 842, 595, 1191, 842 };
        static const char *fn[NPF] = { "16-a4-hoch", "17-a4-quer",
                                       "18-a3-hoch", "19-a3-quer" };
        word f, sz;
        newScore(PR_PIANO, 1, 3, 4, 0, "Format-Test", "Notensatz");
        type("4d^8g_ahc|4dg_g|4e^8cdef|4gg_g|4c8dcha|4h8chag|4f8gahg|2a.");
        ctl(VC_NEXT, 0);
        type("2g^4a|2h.|2c.|2h.|2a.|2g.|4d^hg|2d^.");
        for (f = 0; f < NPF; f++) {
            for (sz = 4; sz <= 5; sz++) {       /* mikro und tiny */
                word i;
                hdr.pageFmt = (byte) f;
                hdr.size = (byte) sz;
                Changed(TRUE);
                CHECK(PgWPt() == pw[f] && PgHPt() == ph[f],
                      "Format %d: %d x %d statt %d x %d", f, PgWPt(), PgHPt(), pw[f], ph[f]);
                CHECK(sp == sz * UPP, "Groesse %d: Linienabstand %d", sz, sp);
                CHECK(DocW() == DOC_M * 2 + pw[f], "Format %d: DocW %d", f, DocW());
                CHECK(nPages >= 1 && nSys >= 1, "Format %d Groesse %d: kein Satz", f, sz);
                LockAll();
                for (i = 0; i < nSys; i++) {
                    CHECK(sys[i].yBot <= PG_H - MG_B + sp,
                          "Format %d Groesse %d: System %d ragt unten heraus (%d > %d)",
                          f, sz, i, sys[i].yBot, PG_H - MG_B);
                    CHECK(col[sys[i].c1].x <= PG_W - MG_R + sp,
                          "Format %d Groesse %d: System %d ragt rechts heraus", f, sz, i);
                }
                UnlockAll();
            }
            hdr.size = 4;                       /* Bild in mikro */
            Changed(TRUE);
            snap(fn[f], 0, 1.0, TRUE);
        }
        /* Maus trifft auch bei mikro (Trefferflaeche wie bei klein) */
        hdr.pageFmt = PF_A4L;
        hdr.size = 4;
        Changed(TRUE);
        {
            MouseReturnParams r;
            sword x, y;
            LockAll();
            x = DOC_M + ColX(0, ON(0, 0)) / UPP + 5;    /* 5 Punkt daneben */
            y = PageTop(0) + (sys[0].sy[0] + sp * 2) / UPP;
            UnlockAll();
            selEv = 0xffff;
            NScoreClass_MSG_META_START_SELECT(x, y, 0, &r);
            CHECK(selEv == 0, "mikro: Note mit der Maus nicht getroffen (sel %d)", selEv);
        }
        /* Speichern und Laden erhaelt Format und Groesse */
        hdr.pageFmt = PF_A3L;
        hdr.size = 4;
        Changed(TRUE);
        fh = FileCreate("FORMAT.NOT", 0, 0);
        CHECK(NContentClass_MSG_NC_WRITE_FILE(fh), "Format: Speichern");
        FileClose(fh, 0);
        NContentClass_MSG_NC_NEW();
        CHECK(hdr.pageFmt == PF_A4P && hdr.size == 7, "Neu: nicht A4 hoch/mittel");
        fh = FileOpen("FORMAT.NOT", 0);
        CHECK(NContentClass_MSG_NC_READ_FILE(fh) == FERR_OK &&
              hdr.pageFmt == PF_A3L && hdr.size == 4 && PgWPt() == 1191,
              "Format nach dem Laden: %d, Groesse %d", hdr.pageFmt, hdr.size);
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
                  hdr.pageFmt == PF_A4P && PgWPt() == 595 && PgHPt() == 842,
                  "Altes Beispiel: Format %d statt A4 hoch", hdr.pageFmt);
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
                  hdr.pageFmt == PF_A4P && hdr.size == 7,
                  "Kaputter Kopf: Format %d, Groesse %d", hdr.pageFmt, hdr.size);
            FileClose(fh, 0);
        }
        /* A3 hoch: Seitenzahl-Grenze wegen der 16-Bit-Koordinaten */
        hdr.pageFmt = PF_A3P;
        CHECK(MaxPages() == 27, "A3 hoch: MaxPages %d statt 27", MaxPages());
        hdr.pageFmt = PF_A4P;
        CHECK(MaxPages() == MAXPAGES, "A4 hoch: MaxPages %d", MaxPages());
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
        hdr.size = 6;
        Changed(TRUE);
        /* ganze Seite zeichnen (Maske riesig) */
        mockFillArea = 0; mockDrawCnt = 0;
        NScoreClass_MSG_VIS_DRAW(1);
        fullArea = mockFillArea; fullCnt = mockDrawCnt;
        /* Ausschnitt wie beim Notenwechsel: 60 x 90 Punkt um eine Note */
        LockAll();
        mockMaskL = DOC_M + ColX(0, ON(0, 2)) / UPP - 30;
        mockMaskT = PageTop(0) + sys[0].sy[0] / UPP - 30;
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
        mockMaskT = PageTop(0) + sys[0].yTop / UPP;
        UnlockAll();
        mockMaskR = DocW();
        mockMaskB = mockMaskT + 300;
        fclose(LOG);
        LOG = fopen("out/17-kopf.log", "w");
        fprintf(LOG, "SIZE %d %d\n", DocW(), DocH() > 1300 ? 1300 : DocH());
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
        mockMaskL = DOC_M + ColX(0, ON(0, 2)) / UPP - 30;
        mockMaskT = PageTop(0) + sys[0].sy[0] / UPP - 30;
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
        DrawEventNow(1, 0, 2);
        UnlockAll();
        printf("Uebermalen: %ld weiss, %d Befehle\n",
               mockWhiteArea, mockDrawCnt);
        CHECK(mockWhiteArea == 0,
              "Uebermalen loescht %ld weiss (Flackern)", mockWhiteArea);
        CHECK(mockDrawCnt > 0, "Uebermalen zeichnet nichts");
    }

    NProcessClass_MSG_GEN_PROCESS_CLOSE_APPLICATION();
    printf("%s (%d Fehler)\n", fails ? "FEHLER" : "alles gut", fails);
    return fails != 0;
}
