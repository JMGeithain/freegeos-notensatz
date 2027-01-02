# Notensatz 2.17 – Architektur (2. Januar 2027)

> **Stand:** Version 2.17 (Capella und MusicXML; Übersetzung mit ResEdit; Quelltext geordnet; Werkzeuge in `GrObjToolControl`; Liedtext je Stimme; Takt- und Tonartwechsel; Leiste links; Staccato, Akzente; zwei Stimmen je Notenzeile; mehrere Noten markieren; Vortragszeichen; Schleife; Ordner, `g_`-Namen; Akkorde, Wiederholungen; weitere Strophen; KR-16 entschärft; Triolen, Transponieren; Korrekturen nach Wilfrieds Rückmeldung,
> siehe README) auf Grundlage von 2.0.1 (Musterumbau: Implementierungen aus
> den `.goh`-Dateien in eigene `.goc`-Übersetzungseinheiten,
> sprechende Variablennamen; Verhalten unverändert), Stufe 2 (Grafikschicht auf `grobj.geo`),
> MIDI-Import, lange Partituren in Seiten-Spalten und fünf kleine
> Werkzeug-Gruppen mit Umbruch im schwebenden Kasten. In Basebox
> geprüft; Johannes' Retest auf seinem System steht aus. Offene
> Punkte stehen unten.

## Dokumentmodell

- Die Partitur (Kopf, Texte, Notenzeilen, Ereignisse) ist eigenes
  Datenmodell und wird aus den Ereignissen gesetzt und gezeichnet
  (`NScore`, VisClass). Noten sind keine Grafikobjekte.
- Freie Grafikobjekte trägt die PC/GEOS-Bibliothek `grobj.geo`
  (muss in `SYSTEM` vorhanden sein) in **zwei Ebenen**: hinter und
  vor den Noten. Zeichenreihenfolge: Blatt, Ebene hinten, Noten,
  Ebene vorn.
- Beide Ebenen sind `NBodyClass` (Unterklasse von `GrObjBodyClass`)
  und teilen sich einen Attribut-Manager (`GrObjAttributeManagerClass`,
  GOAM). Werkzeuge/Steuerungen laufen über einen `NHeadClass`
  (`GrObjHeadClass`).
- Anfassen-überall und Klick-Auswahl über beide Ebenen stammen aus
  Prototyp 1c (bei Johannes bestätigt).
- Der gemeinsame Grafik-Zustand (`GfxState`) liegt im Hauptmodul
  (`notensat.goc`), nicht im Grafikmodul: Methoden des Grafikmoduls
  sahen sonst eine andere Kopie statischer Variablen als direkte
  Aufrufe. Zugriff nur über `GfxStatePtr()`.

## MusicXML-Import (seit 2.15)

- Vier Schichten: `nunzip` liefert den entpackten Text stückweise, `nxmlread`
  daraus Element für Element, `nxml` (MusicXML) oder `ncapx` (Capella, seit
  2.17) die Noten, `nimport` baut die Partitur. `ImportRead` erkennt am ersten
  Element, welcher Leser dran ist. Nichts wird auf die
  Platte entpackt, die ganze Datei steht nie im Speicher.
- Die Datei wird zweimal gelesen: erst die Übersicht (Stimmen, Taktlängen;
  `MSG_NC_XML_SCAN`), dann die gewählten Stimmen (`MSG_NC_XML_IMPORT`).
- Keine Bibliothek `minizip`: Sie gehört nicht zu jeder Ensemble-Fassung, und
  ohne sie startete Notensatz dort nicht.
- Was wegfällt, sammelt `g_importWarning` (`IMW_...`); `ImportReport` nennt es am Ende.
- Speichern (seit 2.16): `nxmlout` schreibt Stimme für Stimme, Takt für Takt
  direkt in die Datei. Lange Textstücke stehen in `XmlPieceTable` (`kxml.goh`),
  damit sie keinen festen Speicher belegen.
- Prüfstand: `test/musicxml/make_probe.py` schreibt eine Datei, in der alles
  einmal vorkommt.

## Ordner und Namen (seit 2.3.1)

Aufteilung nach `TechDocs/Markdown/WhitePapers/pmultiplesource.md`:

| Ordner | Inhalt |
|---|---|
| `Notensat/` | `notensat.goh` (**Haupt-Header, hier anfangen**), `ntypes.goh` (Typen), `nstate.goh` (gemeinsame Variablen), `.gp`, `.rev`, `local.mk` |
| `Main/` | `notensat.goc` (Hauptprogramm), `nstate.goc` (Anfangswerte der gemeinsamen Variablen), `nclasses.goh` |
| `Score/` | `nscore`, `nlayout`, `ndraw`, `ntext`, `nops`, `nmarks`, `nverse`, `nloop`, `nexpr`, `nselect`, `nvoice`, `nmeter` |
| `File/` | `nfile` (Dateien, Abspielliste), `nmidi` (MIDI-Import), `nxmlout` (MusicXML speichern), `nimport` (Import: baut die Partitur, Dialoge), `nxml` (MusicXML lesen), `ncapx` (Capella lesen) mit `nxmlread` (XML lesen), `nunzip` (ZIP entpacken) und der Namenstabelle `kxml.goh`, `nclip` |
| `Graphic/` | `ngrobj` (Grafik auf grobj.geo) |
| `Sound/` | `nsound`, erzeugte Tabellen `kdata.goh` |
| `UI/` | Menüs, Dialoge, Leisten mit ihren Texten |
| `Art/` | Symbole und Notenzeichen (`nicon`, `ntool`, `klogo`, `nglyph`) |
| `Bridge/` | `bridgeManager.asm`; `Asm` darf der Ordner nicht heißen, `mkmf` überschriebe damit die Variable `ASM` |

- In Unterordnern liegender Code verträgt keine Code-Dateien im
  Hauptordner. `@include` nennt den Ordner mit (`"Score/nlayout.goh"`).
- `pmake depend` meldet für `Bridge` „parse error“. Das ist ohne Folgen.
- **Ein Modul bindet nur `notensat.goh` ein**, dazu allenfalls seine
  Datentabellen. Die Reihenfolge der Header steht allein dort.
- **`g_`** steht vor jeder Variablen, die mehrere Module benutzen. Sie stehen
  alle in `nstate.goh`, nach Themen, und in derselben Reihenfolge mit ihren
  Anfangswerten in `Main/nstate.goc`. Was nur ein Modul braucht, ist dort
  `static` und hat kein `g_`. In den Headern der Module stehen keine Variablen.
- **Große Tabellen** (`kdata.goh`, `nglyph.goh`, `kxml.goh`) sind Chunks in den
  LMem-Resourcen `SynthData`, `GlyphData` und `XmlData`: `MemLock(OptrToHandle(@X))`,
  `LMemDeref(@X)`, danach `MemUnlock()`. Der Prüfstand meldet einen
  fehlenden Lock.
- **Begriffe** wie in der SDK-Dokumentation (bluewaysw.github.io/pcgeos):
  Blöcke werden gelockt, nicht „gesperrt“; Chunk und Block haben nur ihre
  GEOS-Bedeutung.
- **Griffe der hinteren Ebene:** `NScore` malt das weiße Blatt über den Body.
  Darum zeichnet `GfxDrawBackHandles()` die Griffe am Ende von
  `MSG_VIS_DRAW` nach (nur `..._RAW`, die Bibliothek invertiert).

### Namen im Quelltext (durchgesehen am 1. Januar 2027)

- **Felder** tragen wie im SDK zwei Großbuchstaben ihrer Struktur:
  `NE_` NEvent, `SH_` ScoreHdr, `SY_` Sys, `CO_` Col, `IT_` Item,
  `PE_` PEvent, `ID_` InstrDef, `VO_` Voice, `MK_` Mark, `RG_` MeterRegion,
  `MN_`/`MS_`/`GR_`/`MW_` für den MIDI-Import.
- **Konstanten** ebenso nach Gruppe: `EF_` Merkmale eines Ereignisses,
  `DU_` Notenwerte, `MM_` Werkzeuge, `TE_` Textarten, `GC_` Befehle im
  Menü Grafik. Alle stehen mit Bedeutung in `ntypes.goh`.
- **Immer gleich benannt:** `part` Stimme 0..7, `staff` Notenzeile 0..3,
  `index` Ereignis in einer Stimme, `event` Zeiger darauf, `column` Spalte
  im Satz, `sys`/`sysIndex` System, `time` Zeit in Ticks, `step` Stufe,
  `alter` Alteration, `gstate` GState.
- **Kurz bleiben** nur `i`, `j`, `k` (Zähler), `n` (Anzahl), `p` (Zeiger
  oder Seite), `x`, `y` mit `x0`/`x1` (Lage), `at`, `to`, `ok`.
- **Vorsilben von Funktionen:** `Mi…` Schritte des MIDI-Imports, `Write…`
  und `Read…` Dateien, `Gfx…` Grafikebenen, `Draw…` Zeichnen,
  `FileNC_…`/`FileNP_…` Körper der gleichnamigen Nachrichten.
- **Kommentare:** größere Funktionen haben einen Kopf (ZWECK, PARAMETER,
  RÜCKGABE, VORGEHEN), kleine eine Zeile davor; gemeinsame Variablen sind
  in `nstate.goh` erklärt.

## Module (Musterumbau 2.0.1, 25. Dezember 2026)

Jede Implementierung ist eine eigene `.goc`-Übersetzungseinheit;
die gleichnamige `.goh` enthält nur Konstanten, Typen und Prototypen
(Anmerkung von RainerB, Jirka Kunze und Wilfried: Code in `.goc` statt `.goh`, sprechende Variablennamen).

- `nmenu.goh`, `ndialog.goh`, `nbar.goh` –
  Oberfläche, nur von `notensat.goc` eingebunden (2.0.2).
- `nscore.goc` – Partiturdaten, Rückgängig; `ntext.goc` –
  Text-Werkzeug und Schrift (2.0.2).
- Jedes Modul braucht ein **eigenes Code-Segment**: Zwei Module im
  selben Segment (`DocCode`) ließen den Linker die `static`-Funktionen
  des zweiten nicht finden.
- `Notensat/Main/notensat.goc` – Hauptprogramm,
  Eingabe, **alle `@method`-Einträge**.
- `Notensat/Main/nclasses.goh` – nur Klassendeklarationen (mit
  `@ifndef`-Schutz; `#ifndef` macht Klassen für den
  GOC-Präprozessor unsichtbar).
- `Notensat/nstate.goh` – alle gemeinsamen Variablen (seit 2.13).
- `Notensat/notensat.goh` – Haupt-Header (seit 2.13), am Ende die Dienste
  des Hauptmoduls.
- `nlayout.goc`, `ndraw.goc`, `nfile.goc`, `nmidi.goc`,
  `nclip.goc`, `nsound.goc` – Satz, Zeichnen, Dateien/Undo,
  MIDI, Zwischenablage, Klang. Schnittstellen in den gleichnamigen
  `.goh`. Exportiert wird nur, was ein anderes Modul ruft; der Rest
  bleibt `static`. Segmentübergreifend gerufene Funktionen dürfen
  nicht `static` sein (Linker meldet sonst „undefined“).
- `Notensat/Graphic/ngrobj.goc` / `ngrobj.goh` – Grafikschicht (Klassen,
  Bodies, Ebenen, Werkzeuge, Transfer), schon vorher eigenes Modul.
- `Notensat/Bridge/bridgeManager.asm` – kleine Assembler-Brücke für
  `MSG_GB_CREATE_GROBJ_TRANSFER_FORMAT` (falsche C-Signatur in
  `grobj.goh`), nach dem Muster von VConvert.
- `Notensat/ntypes.goh` – gemeinsame Typen, u. a. das alte
  Grafikformat für den Konverter.
- Daten-`.goh` bleiben Daten: `kdata.goh` (nur noch in `nsound.goc`
  bzw. `ndraw.goc` eingebunden, nicht doppelt), `nglyph.goh`,
  `ntool.goh`, `nicon.goh`, `klogo.goh`.
- **Texte:** englisch, in lokalisierbaren Resourcen; was das Programm selbst
  zeichnet oder meldet, in `StringsUI`. Übersetzt wird mit ResEdit
  (`Trans/LIESMICH.txt`). `test/uebersetzung_pruefen.py` meldet Texte, die
  seit der letzten Übersetzung neu oder geändert sind.
- **Deutsche Akkordnamen** (H statt B) schaltet der Text `StrNoteB`.
- `platform geos201` in der `.gp`-Datei (Hinweis von RainerB zu
  BBX 4.13). Token `NOTS`/16506 und Code-Ressourcen unverändert.

### Muster-Rezept für die anderen Programme

1. Klassen aus dem Hauptmodul in eine Deklarations-`.goh` ziehen
   (`@ifndef`-Schutz), Objekte bleiben im Hauptmodul.
2. Gemeinsamen Zustand: Deklarationen nach Themen in **einer** `.goh`,
   Definitionen **einmal** in einer eigenen `.goc`. Modul-private
   Variablen und Tabellen bleiben `static` im Modul.
3. Jede Implementierungs-`.goh` wird `.goc`. Sie bindet nur den
   Haupt-Header ein (`<name>.goh`: System-Includes, Typen,
   Klassen, Modul-Schnittstellen, Zustand), dazu `@extern object` und
   `@extern chunk` für die benutzten Objekte und Texte. Ihre
   Schnittstellen-`.goh` enthält Guard, Makros, Typen, Prototypen.
4. **Methoden einer Klasse nur in einer Übersetzungseinheit.**
   Stehen `@method`-Einträge derselben Klasse in mehreren `.goc`,
   erzeugt jede eine eigene `ClassStruct`-Kopie; beim Binden
   gewinnt eine Kopie und die Methoden der anderen werden nie
   gerufen (2.0.1 zuerst: Dokument blieb grau, weil
   `MSG_NC_DOC_LOAD_UI` aus `nfile.goc` nie ankam; Hauptmodul-
   Methoden liefen). Lösung: Einträge als dünne Wrapper im
   Hauptmodul, Körper als normale Funktionen im Modul
   (`FileNC_NEW(pself, oself, message, …)`), `@call self::` wird
   `@call oself::`. Die wenigen Methoden mit `@callsuper()` stehen
   mit ihrem Körper im Hauptmodul.
5. Kryptische Namen sprechend umbenennen (Wortgrenzen, lokale
   `i`/`j`/`x`/`y` bleiben, Datei-Strukturfelder nicht anfassen);
   Fehlgriffe bei gleichnamigen lokalen Variablen prüfen.
6. `local.mk`/Makefile: neue Objekte eintragen, DE/EN inkl. EC
   bauen (0 Warnungen), Host-Prüfstand anpassen (Modul-`.goc` an
   eine Übersetzungseinheit hängen), Basebox: Start, Dokument
   öffnen, Kernfunktionen, Speichern/Wiederöffnen, Hilfe,
   Beenden und GEOS verlassen. Erst danach Paket – Upload nur
   nach Johannes' Freigabe.

## Dateiformate

- GEOS-Dokument: Partitur-Block plus Map-Block mit Body-Block und
  Transferketten der beiden Ebenen.
- `*.NOT` als **NOTSATZ4**: Partitur-Block plus Abbild einer
  VM-Datei mit den Transferketten (Map: Ketten und Mittelpunkte).
- Alte `*.NOT` (NOTSATZ1–3) werden gelesen; die alte Grafik
  (7 Objektarten: Linie, Rechteck, Ellipse, Pfeil, abgerundetes
  Rechteck, Vieleck, Text) macht der Konverter zu grobj-Objekten.

## Undo

- Schnappschuss-Verfahren: Partitur-Bytes plus Fingerabdruck und
  Transferketten beider Ebenen.
- Die Aktionsmeldungen der Bibliothek
  (`MSG_GROBJ_ACTION_NOTIFICATION`) kommen hier nicht an; deshalb
  Commit-Vergleich am Gestenende (`GfxGestureEnd`).
- Fingerabdruck ist derzeit nur die Kinderzahl je Ebene:
  Verschieben/Färben ohne Änderung der Objektzahl erkennt das
  Undo nicht.

## Behoben am 21. Dezember 2026 (Basebox)

- Fehlende Handler `MSG_NB_SEL_GET` und `MSG_NB_CREATE_TRANSFER`
  ergaenzt; Assembler-Bruecke als `_far _pascal` deklariert
  (Stapel sonst falsch aufgeraeumt, KR-09 beim Linie-Ziehen).
- Transferkette direkt im Body erzeugen statt ueber Kopieren:
  Der Schnappschuss ersetzt die Zwischenablage nicht mehr und
  verliert die Auswahl nicht mehr. Wiederherstellen und
  Ebenenwechsel gehen weiter ueber die Zwischenablage und
  ersetzen sie (ehrlich vermerkt).
- Bodies werden beim Laden **nicht** aus der Datei
  wiederverwendet: In ihnen steht Sitzungszustand (Fenster,
  Ziel/Fokus, Auswahl-Array, Skalenfaktor 0), der beim
  Wiedereroeffnen grau haengen liess bzw. KR-07/KR-09/KR-01
  (Division durch Skalenfaktor 0) gab. Massgeblich sind die
  Transferketten der Map; Bodies werden je Laden frisch
  angelegt (`MSG_NB_PREPARE`: kein Default-Ziel/Fokus,
  Skalenfaktor 1/1) und die Ketten eingefuegt. Der alte
  Body-Block bleibt als toter Block in der Datei, die Map
  zeigt beim naechsten Speichern auf den neuen.
- Attach: `VA_DRAWABLE` an Blatt/Bodies, `VUM_MANUAL` statt
  `VUM_NOW` beim Setzen der Attribute (sonst grauer Haenger).
  Detach: Auswahl loeschen, `VUM_NOW` beim Entfernen.
- Schnappschuss nach dem Laden verzoegert (Timer), Einfuegepunkt
  synchron setzen (`@call` statt `@send`).
- Inhalt als `object` statt `ui-object` in der `.gp`-Datei:
  Blatt, Noten, Head, Bodies und Dokument in einem Faden.

## Bewiesen (Basebox, Maria-Kopien, 21. Dezember 2026)

- DE EC: Maria oeffnet, Linie ziehen ohne KR, Auswahl
  („Grafik: 1 markiert“), Speichern (11.560 Byte), Schliessen,
  Wiedereroeffnen in derselben und in frischer Sitzung:
  Partitur und Linie sichtbar, kein KR, kein Haenger.
- Edit-Menue DE: Alles markieren, Ausschneiden/Kopieren/
  Einfuegen/Loeschen aktiv; Kopieren/Einfuegen ueber Menue,
  Undo/Redo (Strg+Z/Y) sichtbar wirksam.
- Neue Linie sofort sichtbar; Dokument schliessen, Programm
  verlassen und PC/GEOS verlassen (Exit to DOS) mit Grafik
  sauber bis zum DOS-Prompt.
- EN EC: Maria mit Linie oeffnet, englische Menues
  (File/Edit/Score/Sound/View/Options/Font/Size/Style/Graphics),
  Edit-Menue mit Undo/Redo/Cut/Copy/Paste/Delete/Select All.
- Build DE/EN, EC/NC: 0 Compiler-Warnungen (Glue-Warnungen zu
  Codegroesse/Fixed Size bleiben). Groessen: DE `notensat.geo`
  127.754, DE EC 161.466, EN `notensen.geo` 127.370,
  EN EC 161.082 Byte (nach der Abspiel-Reparatur unten).
- Host-Tests: `test/harness` 0 Fehler, `midi_check.py`
  in Ordnung. `render.py` bricht an `test/out/17-kopf.log`
  ab (kein Seitenkopf im Protokoll) – offener Punkt des
  Prüfstands, kein Programmfehler-Beweis.

## Abspiel-Reparatur (21. Dezember 2026 abends)

Johannes: „Es lief alles … nur stockender beim Melodie spielen.“
Ursache: `SeqTick` malt je Notenwechsel zweimal den Ausschnitt
(alte Note schwarz, neue grün), und `DrawPage` zeichnete dabei
beide grobj-Ebenen mit – vier `MSG_GB_DRAW` je Note, auch bei
leeren Ebenen. Dazu setzte `Ink()` bei jedem Farbwechsel acht
GState-Werte zurück.

Reparatur:

- `GfxDrawLayer` bekommt den Ausschnitt in Dokumentpunkten und
  zeichnet nur, wenn ein Objekt ihn berührt (4 Punkte Zugabe).
  Leere Ebene: nur die echte Kinderzahl-Abfrage. Die Objekt-
  Rechtecke stehen in einem Zwischenspeicher je Ebene (bis 48
  Objekte, in `GfxState` im Hauptmodul); verworfen wird er bei
  jeder Änderungsmeldung der Bibliothek (außer Auswahl an/aus),
  in `RefreshChildKnown`, beim Leeren und beim Seitenformat-
  Wechsel. Stimmt die Objektzahl nicht mehr, wird neu gefüllt
  statt falsch übersprungen. Mehr als 48 Objekte: echt
  nachsehen ohne Speicher. Rückgabe sagt, ob gezeichnet wurde.
- `Ink()` setzt Raster/Mischart/Farbabbildung/Muster nur noch
  einmal je Zeichendurchlauf bzw. nach einem gezeichneten
  grobj-Durchlauf zurück (`inkReset`) und schickt dieselbe Farbe
  nicht zweimal an den GState.

Bewiesen: Host-Test (`test/harness`, 0 Fehler) zählt je
Notenwechsel ohne Grafik 4 Ebenen-Abfragen, 0 gezeichnet,
2 Ink-Zurücksetzen, Ausschnitt 42×84 Punkte, 0 weiß gelöscht;
Objekt hinter den Noten im Ausschnitt: 1 von 2 Ebenen,
1 Zurücksetzen; Objekt vor den Noten: 1 von 2, höchstens 2.
Basebox/FreeGEOS mit Maria-Kopie (Original unverändert,
SHA-256 geprüft): DE öffnet, Kopf sofort sichtbar, F5 spielt
mit grüner Note; Linie hinter den Noten und Linien vor den
Noten gezeichnet, danach Abspielen ohne Absturz, Linien
bleiben; EN öffnet (englische Menüs) und spielt grün.
Nicht bewiesen: dass es auf Johannes' Hardware nicht mehr
stockt (Basebox ist schneller; Timing hängt an der absoluten
Uhr, nicht an der Zeichenzeit). Flackern ist in Standbildern
nicht messbar; der Host-Test zeigt 0 weiß gelöschte Fläche.

## Grenzen / nicht bewiesen

- Bei einer Datei mit drei grossen Linien waren die Linien
  nach dem Wiedereroeffnen erst nach Scrollen sichtbar und
  wirkten nach unten versetzt; bei einer Linie war das
  Wiedereroeffnen korrekt sichtbar. Ursache (Einfuegepunkt/
  Ansicht-Ursprung) ist nicht abschliessend geklaert.
- Klick-Auswahl einer duennen Linie nach dem Wiedereroeffnen
  hier nicht sicher getroffen (Alles markieren geht);
  Anfassen-ueberall war in Prototyp 1c bei Johannes bestaetigt.
- Nicht einzeln bewiesen: alle Grafikarten, Ebene hinter/vor
  im Volltest, Einfaerben, Drehen, Gruppieren, Duplizieren,
  Ausrichten, NOTSATZ4 mit Grafik, GeoDraw-Zwischenablage,
  Druck A4 farbig/A3 quer, Abspielen flackerfrei,
  maximiert/klein, App-Wechsel/Verkleinern (Johannes' Haenger
  nicht abschliessend behoben bewiesen), Konverter der
  7 Alt-Arten in Basebox, NC-Fassungen in Basebox.
- Undo-Fingerabdruck nur Kinderzahl: Verschieben/Faerben ohne
  Aenderung der Objektzahl erkennt das Undo nicht sicher.
- Erster Grafik-Eingriff vor dem Timer-Schnappschuss nach dem
  Laden (ca. 30 Ticks) kann den Undo-Vorherstand verpassen.

## Auftakt und Warnfarbe

- `pickup` zählt **Achtel** (schon in 1.4): Maria `pickup=1` heißt
  24 Ticks Auftakt bei Viertel-Ereignissen.
- Rote Noten (in Basebox blau, Rot/Blau vertauscht) sind die
  Warnfarbe für Ereignisse über den nächsten Taktstrich hinaus.
- Maria enthält einen kurzen Zwischentakt; `pickup=1` ist der
  Workaround, damit spätere Taktstriche wie im PDF liegen.
  Eine automatische Konvertierung alter Werte würde Maria
  verschlechtern (15 → 24 Überhänge) und wird **nicht** eingebaut.
  Wer will, stellt im Partitur-Dialog `Auftakt = 2`; dann
  verschieben sich spätere Taktstriche.

## Dank

Danke an Wilfried, Falk und Hubert für Hilfe und Rückmeldungen
sowie an Rainer (RainerB) und Jirka Kunze für die Kritik an
`.goh`-Implementierungen und Projektstruktur, die in Stufe 2
aufgenommen wurde.

## MIDI-Import aus PR #5 (22. Dezember 2026, Nacht)

Quelle: PR #5 „Notensatz 1.5: MIDI-Datei importieren“, Branch
`midi-import-1.5`, Stand `269542c72ae14fabd06808b9ed1c69d6ae56d880`
auf 1.4-Basis, auf Johannes' ausdrückliche Freigabe geholt, gebaut,
in Basebox geprüft und auf `grobj-2.0` portiert. Kein Upload/Push/
Merge, `main` unverändert.

- `Notensat/nmidi.goh` ist die 1084-zeilige `.goh`-Implementierung
  aus dem PR. Ehrlich: Sie bleibt `.goh` (RainerB/Jirka-Kritik) und
  wird nicht vermehrt; neue Logik gehört in eigene Module.
- Menü/Dialog sind echte PC/GEOS-Elemente (GenTrigger,
  GenFileSelector `*.MID`, Hilfe-Kontext `DATEIEN`), DE/EN mit
  Hotkey D. Ressourcen `MidiInCode`/`MidiBuildCode`/`MidiTextCode`
  in beiden `.gp`-Dateien.
- Export (`nfile.goh` WriteMidi) schreibt FF-7F-Blöcke `NS`
  (ScoreHdr+ScoreText) und `NL` (alle Strophen je Spur);
  `HdrCheck` prüft Kopfwerte gemeinsam für `*.NOT` und MIDI.
- KR-09 (Johannes, 1.5, einmal beim Speichern nach Import, Datei
  unbekannt; andere Datei ging): In Basebox mit 1.5 und
  `MENUETT.MID` sowie Maria-MIDI **nicht reproduziert** (Speichern,
  `*.NOT`-Export, MIDI speichern ohne Absturz). Härtungen als
  Hypothese: Import-Ziel `curDoc` statt Vorlage `@NContent`,
  Auftakt-Validierung in `HdrCheck` und im NS-Import,
  Alloc-Fehlerpfad ohne stale Zeiger, `ioH = NullHandle` und
  `Changed(TRUE)` nach Import (dirty, Relayout, sauberer
  Schnappschuss mit Transferketten beider Ebenen).
- Beweisstand: DE/EN NC/EC 0 Compiler-Warnungen (bekannte
  Glue-Warnungen bleiben), Host 0 Fehler inkl. Szenario 18,
  Basebox 2.0: MENUETT/Maria-MIDI/fremde 6-Stimmen-Datei
  importiert, gespeichert, geschlossen, wieder geöffnet, Menuett
  abgespielt. Maria-Abspielen nach Import war in Basebox nicht
  sichtbar zu starten (offen). In langer Sitzung einmal KR-16
  (Speicher voll) mit grauer Ansicht, frisch ging es – Ursache
  offen (Leck oder knapper Speicher). Johannes' Retest auf seiner
  Hardware entscheidet, ob der KR-09 weg ist.
- Größen: DE NC 139.284, DE EC 178.888, EN NC 138.836,
  EN EC 178.440 Byte. Nur eine Sprachfassung in `WORLD`,
  `grobj.geo` in `SYSTEM`.

## Fehlerfix 22.12.2026 (Johannes' Retest)

- Ansichtssprung: `Changed()` (notensat.goc) ruft `ShowCursor()`
  nur noch ohne `inGfxNotify`, ohne Grafik-Werkzeug und ohne
  Grafik-Markierung; `GfxUndoKey()` setzt `inGfxNotify` um
  `Changed(TRUE)`. `Relayout()` (nlayout.goh) meldet
  `MSG_GEN_VIEW_SET_DOC_BOUNDS` nur bei neuer Ansicht oder
  geänderter Dokumentgröße. `GfxSetBounds()` (ngrobj.goc) setzt
  Body-Grenzen/Positionen/Größen nur bei echter Größenänderung
  (Merker werden in `GfxDocAttach()` zurückgesetzt).
- Markierung/Entf: `GfxDrawHandles(gs, zoom)` malt eigene
  Griff-Quadrate an Ecken/Kantenmitten/Mitte der Objektgrenzen
  beider Ebenen als letzte Schicht in `MSG_VIS_DRAW`. Die
  Invert-Griffe der Bibliothek blieben hier unsichtbar
  (`DRAW_HANDLES` verlangt `GOTM_SYS_TARGET`, RAW/FORCE ohne
  Wirkung in Basebox). `GfxKeyAction()`/`GfxKey()` behandeln nur
  Entf/Rückschritt, Pfeile (1 Punkt, mit Umschalt 10) und Esc;
  alles andere geht an die Partitur weiter. `GfxDeleteSel()`
  löscht Markierungen auf beiden Ebenen. Textrahmen-Edit-Grab im
  Body bleibt unangetastet.
- Abspielen: `DrawPlayChanges()` (nfile.goh) übermalt alle
  geänderten Stimmen eines Ticks in einem Ausschnitt je System;
  `SeqTick()` und `StopPlay()` nutzen es. `playClip` (ndraw.goh)
  lässt Klammern, Schlüssel/Tonart/Taktart, Taktnummer und
  Liedtext im Abspiel-Ausschnitt weg und begrenzt
  Nachbar-Ereignisse auf den Ausschnitt. `GfxDrawLayer()`
  beschneidet den Clip auf die Schnittmenge aus Seite und
  Ausschnitt. Scroll nur bei Systemwechsel, Tonzeiten aus
  absoluter Uhr (`playT0`/`TimerGetCount()`).
- Host-Abschnitt 19 misst: 4 Stimmen zugleich 8 Befehle,
  2 Ebenen gefragt, 0 gezeichnet, 1 Ink-Reset, 0 weiß; alter Weg
  32 Befehle. Große Ellipse vorn: 1 von 2 Ebenen, Ausschnitt
  80×304 Punkte.
- Basebox (Maria-Kopie): Ellipse/Rechteck/Linie ohne Sprung,
  Griffe bleiben, Entf ohne Sprung, hinter den Noten, F5
  mehrstimmig grün, MIDI-Export (3.994 Byte, MThd) und
  Re-Import, Speichern/Wiederöffnen mit Ellipse, EN
  öffnen/Menüs/F5/Grafik, DE-EC Rauchtest, Exit zu DOS.
  Johannes' Retest entscheidet über das Holpern auf seiner
  Hardware. Größen: DE NC 141.308, DE EC 181.556, EN NC
  140.860, EN EC 181.108 Byte, 0 Compiler-Warnungen.

## Redraw-Fix 22.12.2026 (Johannes' Retest)

Johannes bestätigte Ansicht, Griffe, Entf, Abspielen mit Grafiken
dahinter und MIDI Import/Export. Einziger offener Fehler: Beim
Grafik anklicken, duplizieren oder verschieben baute sich der
Bildschirm gefühlt 2–3 mal auf.

Ursache: Dieselbe Geste invalidierte mehrfach hintereinander.
`MSG_META_LARGE_END_SELECT` bzw. die Befehle in `ngrobj.goc`
(`GfxArrange`, `GfxDeleteSel`, `GfxToLayer`, Pfeile,
Zwischenablage) riefen `InvalidateAll()`, danach zeichnete
`Changed(TRUE)` im Gestenende (`GfxGestureEndNow`), und der
Handler `MSG_NP_GFX_END` invalidierte unbedingt noch einmal.
Gezählt: Anklicken/Verschieben 2 volle Aufbauten, Duplizieren/
Löschen 3, Klick auf die andere Ebene 3 (zusätzlich beim
Drücken), Hinter/Vor die Noten 4. Dazu setzte `Changed()` bei
jeder Grafik-Änderung den Notensatz neu (`Relayout`), obwohl
sich keine Note geändert hatte.

Fix — genau ein Aufbau je Geste/Befehl, am Gestenende:

- `GfxGestureEndNow()` gibt zurück, ob `Changed()` schon
  gezeichnet hat (Stand geändert). Der Handler zeichnet nur,
  wenn noch nicht gezeichnet wurde (Anklicken/Verschieben:
  Stand gleich, Griffe/neue Lage einmal zeigen).
- Die Zwischenstationen in `ngrobj.goc` invalidieren nicht mehr
  selbst (Mausende, Menübefehle, Löschen, Ebenenwechsel,
  Pfeile, Ausschneiden/Einfügen). Ausnahmen mit eigenem
  einzigen Aufbau: Alles markieren und Esc (kein Gestenende,
  keine Dokumentänderung) und der Klick auf die andere Ebene
  (Griffe sofort beim Drücken; `redrawDone` in `GfxState`
  verhindert den zweiten Aufbau am Gestenende, solange sich
  nichts geändert hat).
- Kopieren zeichnet gar nicht mehr neu (am Bild ändert sich
  nichts), nur die Statuszeile wird aufgefrischt.
- `gfxOnlyChange`: Bei reiner Grafik-Änderung (Gestenende,
  `GfxChangedNotify`) entfällt `Relayout` in `Changed()`.
  Rückgängig setzt den Merker nicht, dort können Noten
  zurückkommen.
- Die Statuszeile frischt der Gestenende-Handler immer auf
  (kein voller Aufbau): Beim Ebenen-Klick stand dort in
  Basebox einmal noch der Takt statt „Grafik: 1 markiert“,
  obwohl die Griffe sichtbar waren.

Messwerte (Host-Prüfstand Abschnitt 20, Zähler
`mockInvalidateAll` für volle Neuzeichnungen im Hauptmodul;
der zusätzliche Aufbau in `ngrobj.goc` ist im Code gezählt):
vorher Anklicken/Verschieben 1 + 1 = 2, Duplizieren 2 + 1 = 3,
Löschen 2 + 1 = 3, Ebenen-Klick 3; nachher je 1, Ebenen-Klick
1 beim Drücken und 0 am Gestenende. Dirty und Undo-Schritt
beim Duplizieren bleiben geprüft, Anklicken macht nicht
schmutzig.

Bewiesen hier: Host 0 Fehler, `midi_check.py` in Ordnung,
DE/EN NC/EC 0 Compiler-Warnungen (Glue-Warnungen
`ngrobj_TEXT`/Fixed Size bleiben). Basebox mit Maria-Kopie
(Original unverändert, SHA-256 geprüft): Ellipse anklicken
(Griffe bleiben, „Grafik: 1 markiert“, Ansicht steht),
duplizieren, verschieben, hinter die Noten, F5 mehrstimmig
grün, Entf löscht beide Ellipsen ohne Sprung, Speichern/
Wiederöffnen mit Ellipsen, Ebenen-Klick mit Status, EN
öffnen/Ellipse/Duplicate/Delete/F5, PC/GEOS sauber zu DOS
verlassen (Screenshots `bilder/basebox-redraw-*.png`).
Nicht bewiesen: die Zahl der Aufbauten auf Johannes'
Hardware — Basebox ist zu schnell zum Zählen, gezählt wurde
im Host-Test; sein Retest entscheidet. Größen: DE NC
141.324, DE EC 181.584, EN NC 140.892, EN EC 181.152 Byte.
Nichts hochgeladen, `main` unverändert.

## KR-16 und Grafik-Menü 22.12.2026 (Johannes' Retest)

Menü: „Aktive Ebene: hinter/vor den Noten“ (EN „Active layer:
behind/in front of the notes“) ist die Zeichenebene für neue
Grafiken; „Hinter die Noten legen“ / „Vor die Noten holen“
verschiebt die markierte Grafik. Doppelte Hotkeys beseitigt
(DE Nach vorn c, Nach hinten t, Grafik löschen s; EN Bring
forward w, Send backward c; Ebenen DE h/v, EN b/f).

KR-16-Reproduktion (Basebox, erzeugte Partitur 4 Stimmen × 1200
Viertel, 30 Seiten, Ellipse, GeoDraw parallel): verschieben,
F5, File-Menü → KR-16, Ansicht grau. Ohne zweites Programm kein
KR-16. Nach den ersten Speicher-Senkungen kam KR-16 später in
derselben Sitzung wieder (Exit) — Anhäufung.

Ursachen und Fixes:

- **System-Undo der Bibliothek (Anhäufung):** grobj zeichnet
  jede Geste als Undo-Kette mit Objektkopien auf
  (`grobjUndo.asm`, VM-DB-Items im Clipboard-/Undo-File).
  Unser Strg+Z ist das eigene Schnappschuss-Undo, das
  System-Undo wird nie abgespielt, die Ketten blieben im Heap.
  Fix: `GfxGestureBegin()` klammert mit
  `MSG_GEN_PROCESS_UNDO_IGNORE_ACTIONS(TRUE)` aus (leert
  zugleich eine alte Kette), `MSG_NP_GFX_END` gibt mit ACCEPT
  wieder frei; Tiefenzähler `gfxUndoDepth` für verschachtelte
  und gesammelte Gestenenden. Farb-/Liniensteuerungen ohne
  Geste: `GfxChangedNotify()` leert die Kette mit
  IGNORE(TRUE)+ACCEPT. Verschachtelte IGNORE/ACCEPT in
  `GfxToLayer`/Restore/Konvertierung bleiben paarig.
- **Undo-Budget:** `UNDO_BYTES` 400.000 je Stapel → 96.000 für
  Undo+Redo zusammen (`UndoPut` zählt beide).
- **Schnappschuss-Größe:** `SnapTake()` rechnet die Größe vorher
  exakt aus; über `IO_MAX` (65.000) Rückgabe `NullHandle` ohne
  Belegung und ohne Transferketten (vorher: Ketten erzeugen,
  in 1-KB-Schritten bis 65 KB wachsen, alles wegwerfen — bei
  jedem Gestenabschluss). `IoWrite` wächst um mindestens
  8 KB bzw. 50 %. Block wird exakt geholt, kein
  abschließendes Schrumpfen.
- **Verschieben ohne Schnappschuss:** `SnapSameGfx()` vergleicht
  die gespeicherten Fingerprints (Objektzahl je Ebene) mit den
  aktuellen; gleich → kein neuer Schnappschuss, ein Aufbau wie
  bisher. Verhalten äquivalent, weil die Partitur sich während
  einer Grafik-Geste nicht ändert und der Fingerprint nur die
  Objektzahl kennt (Verschieben/Färben/Drehen war schon vorher
  kein Undo-Schritt).
- **Kein sauberer Stand möglich:** `CleanSnapRefresh()` gibt
  dann Undo- und Redo-Stapel frei, statt alte Schnappschüsse
  im knappen Heap zu halten. Bei Partitur über 64-KB-Block
  gibt es ehrlich kein Rückgängig, aber kein KR-16.
- **Abspiel-Liste:** Kapazität aus wirklicher Tonzahl statt
  immer `MAXPEV` (7000 × 8 = 56 KB, Merge-Block noch einmal
  56 KB, beide zugleich gesperrt); Merge-Block nur `nPlay`
  Einträge, danach `hPlay` auf `nPlay` geschrumpft,
  `PlayAdd` prüft `playCap`, `StopPlay` gibt `hPlay` frei.
- **Satz-Blöcke:** Spalten exakt nach verschiedenen
  Einsatzzeiten aller Stimmen gezählt (Merge wie Layout
  Schritt 2, ohne Belegung) statt Summe aller Ereignisse
  (RIESIG: 5104 → 1502 Spalten, 41 KB → 12 KB). Nach dem Satz
  schrumpfen `hCol`/`hLw` auf `nCol+16`, `hSys` auf `nSys+8`
  (Systeme-Schätzung Takte: 300 → rund 60); `LayoutSize`
  wächst bei Bedarf nach, Fehlschlag beim Schrumpfen ist kein
  Fehler.

Messwerte (Host Abschnitt 21): zu großer Schnappschuss 0
Ketten, mittlerer 51.632 Byte, Verschieben 0 Ketten und 1
Neuzeichnung, Duplizieren weiterhin Ketten und Undo-Schritt,
Undo 51.632 von 96.000 Byte Budget, Abspielen 6400 Einträge in
51.200 Byte Block exakt, nach Stopp frei, Satz 1000 Spalten
(Block 1005), 50 Systeme (Block 58), System-Undo nach Geste
freigegeben, Undo bei zu großer Partitur frei.

Bewiesen hier: Host 0 Fehler, DE/EN NC/EC 0
Compiler-Warnungen (Glue-Warnungen bleiben). Basebox: KR-16-
Folge (RIESIG, Ellipse, GeoDraw parallel, verschieben, F5,
Esc, File-Menü) danach ohne KR-16, weiter mit Duplizieren,
achtmal Verschieben, F5, Entf, File-Menü, Exit mit
Verwerfen-Rückfrage; Maria DE Ellipse/Grafik-Menü/F5/
Speichern/Wiederöffnen mit Ellipse; EN nur `notensen.geo` in
`WORLD`, `grobj.geo` in `SYSTEM`, Maria/Graphics-Menü/
Ellipse/Duplicate/Delete/F5; PC/GEOS sauber zu DOS verlassen.
GeoWecker stand im Testdrive nicht zur Verfügung, GeoDraw ist
schwerer. Ob KR-16 auf Johannes' System weg ist, zeigt sein
Retest. Größen: DE NC 142.484, DE EC 183.192, EN NC 142.052,
EN EC 182.760 Byte. Nichts hochgeladen, `main` unverändert,
1.4 ausgeliefert.

## KR-16 zweite Runde und Abspielanzeige (22.12.2026)

- **Schnappschuss-Gesamtgrenze:** `SNAP_BYTES` (96.000) gilt für sauberer
  Stand + Undo + Redo zusammen (`SnapTotal()`), nicht mehr nur für die
  Stapel. `CleanSnapRefresh()` berechnet `SnapNeed()` und gibt alte
  Schritte schon vor `SnapTake()` her (`SnapDropOldest`/`SnapTrimStacks`),
  damit die Belegungs-Spitze beim Klick/Gestenbeginn wegfällt.
  `UndoPut()` und `GfxGestureEndNow()` halten die Grenze nach dem Legen,
  ohne den jüngsten Schritt sofort zu opfern. Bei mittlerer Partitur
  (Schnappschuss 51.632 Byte) bleibt nur der saubere Stand; kleine Partitur
  behält viele Schritte (Host: 28 Schritte, Summe 15.316 Byte).
- **Klick ohne Grafiktreffer:** `NoteMouseDown()` zeichnet über
  `Changed(FALSE)` alle Schichten; `ngrobj.goc` setzt dann `redrawDone`,
  das Gestenende invalidiert nicht ein zweites Mal. Klick neben allen
  Systemen (`FALSE`) zeichnet wie bisher am Gestenende einmal.
- **Abspiel-Liste ohne zweiten Block:** `BuildPlay()` zählt exakt wie
  erzeugt (ab `from`, ohne Pausen und angebundene „an“-Einträge) und
  mischt die geordneten Stimmen-Läufe im selben Block
  (`PlayMergeRuns`/`PlayRotate`/`PlayReverse`, aus vor an bei gleicher
  Zeit). Host misst genau eine Belegung.
- **Abspiel-Tick:** `ArmSeqTimer()` stellt einen Einmal-Zeitgeber;
  `SeqTick()` stellt ihn am Ende wieder, solange gespielt wird. Höchstens
  ein Tick unterwegs, keine Warteschlangen-Flut auf langsamer Hardware.
  Roll-Rechteck nur Spalte der klingenden Note ±24 statt Seitenbreite.
- **Einsatzzeiten exakt:** `onOfs[s]`/`onCap` statt `onStride`; jede
  sichtbare Zeile bekommt `stN[s]+1` Einträge, Block wächst mit 1 KB Luft
  und schrumpft bei viel Überschuss.

Bewiesen hier: Host 0 Fehler (Abschnitte 21/22), DE/EN NC/EC 0
Compiler-Warnungen (Glue-Warnungen bleiben). Basebox DE: RIESIG.NOT
(30 Seiten) + GeoDraw parallel, Klick ohne KR-16, Abspielanzeige folgt und
rollt, Esc stoppt, Ellipse/Duplizieren, Exit mit Rückfrage, PC/GEOS sauber
zu DOS verlassen; EN nur eine Sprachfassung in `WORLD`, Maria-Kopie,
Graphics-Menü, sauber zu DOS verlassen. GeoWecker stand nicht zur
Verfügung; Johannes' Hardware und Stück sind der Maßstab. Größen: DE NC
143.628, DE EC 185.020, EN NC 143.180, EN EC 184.572 Byte. Nichts
hochgeladen, `main` unverändert, 1.4 ausgeliefert.


## Lange Partituren und eigene Werkzeug-Gruppe (22.12.2026)

- **Seiten in Spalten:** `MAXPAGES` 200 statt 30. `MaxRows()` (A4 hoch
  38, A3 hoch 27) begrenzt nur noch die Spaltenhöhe, damit `DocH` in
  16 Bit bleibt; `PageLeft(p)`/`PageTop(p)` geben die Lage in Spalte
  `p/MaxRows`, Zeile `p%MaxRows`. `PageAt()`/`PageInRect()` für Maus,
  Textklick und Sichtbarkeit je Seite. Alle Zeichenwege (Noten, Cursor,
  Abspiel-Ausschnitt, Druck-Ursprung, grobj-Ebenen, Einfügepunkt,
  NOTSATZ1-3-Konverter) rechnen über `PageLeft/PageTop`; das
  Zeichnen fragt nur Seiten im Ausschnitt. `GfxLayoutChanged(oldW,oldH)`
  schiebt Grafikobjekte nur bei Formatwechsel (alte Lage aus der
  Objektmitte in alter Anordnung), beim bloßen Wachsen bleibt alles
  stehen. `MAXPEV` 8000 (64.000 Byte Block), übrige Grenzen unverändert.
  Gemessen an Johannes' MIDI-Kopie: 51 Seiten, 101 Systeme, 2 Spalten,
  Dokument 1238×32620, Abspielliste 6748, Datei 51.153 Byte (Host-Probe).
- **Eigene Werkzeuge als Gruppe:** `NNoteControlClass` (GenControl,
  kein Dialog, `ATTR_GEN_CONTROL_PROHIBIT_UI`), 10 Merkmale ohne Lücke
  (Notenwerte, Punktiert, Kreuz, b, Auflösungszeichen, Haltebogen,
  Pause, Werkzeugwahl, Abspielen, Stopp), Vorlagen in der nicht
  ablösbaren Ressource `NNoteToolUI`, INI-Schlüssel `NoteTools`.
  Die Steuerung hängt unsichtbar im Optionsmenü (sonst wird die Gruppe
  nie aufgebaut, Vorbild IconEd) und steht auf der Self-Load-Liste;
  `NToolControl` zusätzlich auf der Active List, `NShowBarList` auf der
  Startup-Load-Liste, App-Kategorie `[Notensatz]`. Notenleiste ist ein
  Werkzeugkasten mit der Gruppe `NNoteTools` und steht in der
  Leisten-Liste. *Einstellungen speichern* sendet
  `MSG_META_SAVE_OPTIONS` an die App (wie GeoWrite); *Werkzeuge zeigen*
  ist eine Boolean-Gruppe mit INI-Schlüssel `showBars`, zusätzlich über
  `ReadSettings/WriteSettings` gesichert. `ApplyBars()` verbindet
  Zeigen-Maske und Benutzerebene (Grafikleiste nur Profi).
  `NoteToolObj()` findet das sichtbare Werkzeug im duplizierten Block
  (`TEMP_GEN_CONTROL_INSTANCE`) und gibt 0 bei ausgeblendetem Werkzeug;
  Notenwert-/Punkt-Sync läuft darüber.
- Bewiesen: Host 0 Fehler (Abschnitte 23/24), DE/EN NC/EC 0
  Compiler-Warnungen, Basebox DE/EN wie in README beschrieben
  (MIDI-Ende Takt 100, Werkzeug-Gruppe, Persistenz über Neustart,
  sauber zu DOS). Alter `PRIVDATA\STATE`-Zustand der Vorversion gab
  einmal KR-09 beim Start. Größen: DE NC 147.626, DE EC 188.578,
  EN NC 147.146, EN EC 188.098 Byte. Nichts hochgeladen.

## Werkzeug-Gruppe aktiv, schwebender Kasten vorn (22.12.2026)

- **Ursache:** Die zehn Vorlagen in `NNoteToolUI` hatten
  `~(GS_USABLE | GS_ENABLED)`. `GenControlGenerateToolboxUI`/
  `ProcessChildren` (`Library/User/Gen/genControl.asm`) setzen kopierte
  Werkzeuge nur usable und geben den Enabled-Stand der Steuerung an die
  Werkzeug-Gruppe (`toolParent`) weiter; `GenControlSetEnabled` ruft dafür
  `GenControlUpdateToolEnableStatus`, weil die Gruppe generisch nicht Kind
  der Steuerung ist. GEOS-eigene Steuerungen nehmen Vorlagen nur
  `-usable` (z. B. `Library/Text/UI/uiFont.ui`). IconEd nimmt auch
  `-enabled`, schaltet seine Kopien aber selbst frei — dieser Teil fehlte,
  also blieben alle Kopien grau, auf jeder Leiste. Nur `@NToolbar` in
  `NEnableList` reichte für andere Leisten nicht, und `NFloatBox` hatte
  keine Fensterpriorität.
- **Fix (`notensat.goc`, keine neue `.goh`-Logik):** Vorlagen nur
  `& ~GS_USABLE`; `@NNoteControl` in `NEnableList` (direkte
  Enabled-Nachricht an die Steuerung, Bibliothek reicht an die Gruppe
  weiter, wo immer sie liegt); Steuerung startet ohne Dokument
  deaktiviert. `MSG_GEN_CONTROL_TWEAK_DUPLICATED_TOOLBOX_UI(toolBlock,
  toolboxFeatures)` schaltet bei jedem Gruppen-Aufbau nur sichtbare
  Kopien per `@send MSG_GEN_SET_ENABLED(VUM_MANUAL)` frei und
  synchronisiert Notenwert (`MSG_GEN_ITEM_GROUP_SET_SINGLE_SELECTION`),
  Punkt (`MSG_GEN_BOOLEAN_GROUP_SET_GROUP_STATE`) und Werkzeugwahl;
  ausgeblendete Kopien werden nicht angesprochen (Bibliothek löscht sie
  danach). `NFloatBox`: `GIT_COMMAND` plus
  `ATTR_GEN_WINDOW_CUSTOM_WINDOW_PRIORITY = WIN_PRIO_ON_TOP` (8, vor dem
  Rest des Programms; modal 6 bleibt darüber, wie IconEd). Keine
  zusätzliche `MGCNLT_ACTIVE_LIST`: GenControl verwaltet das selbst, EC
  lief ohne Beschwerde.
- Bewiesen: Host 0 Fehler (Abschnitt 25: 13/3/0 Nachrichten),
  `midi_check.py` in Ordnung, DE/EN NC/EC 0 Compiler-Warnungen. Basebox
  DE/EN/EC, Maria-Kopie, Neustart-Persistenz und sauberes Verlassen wie
  in README beschrieben. Größen: DE NC 147.854, DE EC 189.042, EN NC
  147.358, EN EC 188.546 Byte. Nichts hochgeladen, `main` unverändert.

## Fünf kleine Werkzeug-Gruppen (22.12.2026)

- **Warum:** Eine große Gruppe bricht im schwebenden Werkzeugkasten
  nicht sinnvoll um. Jetzt fünf Gruppen: Notenwerte (Notenwerte,
  Punktiert), Zeichen und Pause (Kreuz, b, Auflösungszeichen,
  Haltebogen, Pause), Basiswerkzeuge (Zeiger, Noten, Text),
  Zeichenwerkzeuge (Linie bis Textrahmen), Abspielen (Abspielen,
  Stopp); EN entsprechend.
- **Aufbau (`notensat.goc`, keine neue `.goh`-Logik):** Fünf
  Steuerungen der Klasse `NNoteControlClass`, unterschieden über das
  Instanzfeld `NNCI_group` (0–4). `NoteToolTables()` liefert je Gruppe
  Werkzeug-Tabelle, Namens-Tabelle und INI-Schlüssel (`NoteTools`,
  `SignTools`, `MouseTools`, `DrawTools`, `PlayTools`) — bewusst keine
  Zeiger-Tabelle in gemeinsam genutzter Code-Ressource.
  `MSG_GEN_CONTROL_GET_INFO` und
  `MSG_GEN_CONTROL_TWEAK_DUPLICATED_TOOLBOX_UI` arbeiten
  gruppenabhängig; TWEAK schaltet nur sichtbare Kopien frei und
  synchronisiert Notenwert, Punkt und Werkzeugwahl.
  `NoteToolObj(ctrl, tmpl, feat)` adressiert den duplizierten Block der
  jeweiligen Gruppe.
- **Aktiv/Vordergrund:** Alle fünf Steuerungen hängen unsichtbar im
  Optionen-Menü, stehen auf der Self-Load-Options-Liste und in
  `NEnableList` (ohne Dokument gesperrt, mit Dokument aktiv, egal wo
  die Gruppe liegt). `NFloatBox` behält `GIT_COMMAND` und
  `ATTR_GEN_WINDOW_CUSTOM_WINDOW_PRIORITY = WIN_PRIO_ON_TOP`.
- **Reihenfolge:** Alle fünf Gruppen starten auf `NToolbar`. In
  `NToolGroupList` stehen die vier neuen Gruppen am Ende, nach den
  grobj-Gruppen, weil `toolLayout` Gruppennummern speichert — so
  verschiebt eine gespeicherte Einrichtung keine falschen Gruppen.
  Merkmal-Bits je Gruppe ab `0x001` ohne Lücke, Masken `0x3`, `0x1f`,
  `0x1`, `0x1`, `0x3`.
- **Geteilte Werkzeugwahl:** `NMouseList` (Zeiger, Noten, Text) und
  `NDrawList` (sieben Zeichenwerkzeuge), beide
  `GIGBT_EXCLUSIVE_NONE`; `SyncMouseTools()` setzt beide auf `sMouse`
  (fehlende Kennung = keine Markierung). `MSG_NC_SET_MOUSE` fängt
  Auswahl `> MM_G_FRAME` (z. B. `-1` beim erneuten Klick) ab und setzt
  die Markierung zurück.
- **Umbruch:** `HINT_ALLOW_CHILDREN_TO_WRAP` nur an den Leisten und am
  schwebenden Kasten, nicht innen in Gruppen/Listen — innen gequetscht
  wurde die erste Gruppe im ersten Basebox-Versuch auf zwei Symbole.
  So rutscht jede Gruppe als Ganzes in die nächste Zeile; Mindestbreite
  ist die breiteste Gruppe (Zeichenwerkzeuge).
- Bewiesen: Host 0 Fehler (Abschnitte 24/25), `midi_check.py` in
  Ordnung, DE/EN NC/EC 0 Compiler-Warnungen; Basebox DE (alle Gruppen
  in den Kasten, drei Breiten, Werkzeuge/Abspielen/Stopp im schmalen
  Kasten, Vordergrund, Stopp ausblenden, Einstellungen speichern,
  Neustart-Persistenz), EN und DE EC kurz. Größen: DE NC 149.114,
  DE EC 190.546, EN NC 148.634, EN EC 190.066 Byte.

## Triolen und Transponieren (2.1, 23.12.2026)

- **Modul `nops.goc`/`nops.goh`** (Ressource `NoteOpsCode`):
  `TripletGroupLength`, `TransPlan`, `TransEvents`. Keine Oberfläche, kein Zugriff
  auf die Partitur; der Aufrufer sperrt den Block.
- **Datenmodell:** Merkmal `EF_TRI` (8) in `NEvent.NE_flags`, `EvTicks` liefert
  2/3. TPQ 48 geht bei allen Werten auf. Dateikennung bleibt `NOTSATZ4`.
- **Gruppen** werden nicht gespeichert, sondern je Takt aus den Dauern
  gebildet: voll bei Viertel, Halbe, Ganze; kürzer nur bei drei gleichen
  Noten.
- **Zeichnen:** `DrawTriplets` nach den Balken; `StaffExtent` hält zwei
  Linienabstände frei. Beim Abspielen übersprungen, außer wenn der Cursor
  gelöscht wird (`cursorClip`), weil sein weißer Strich die Klammer trifft.
- **MIDI-Import:** `MiTripletScan` zählt je Viertel und Notenzeile die Abstände
  der Tonanfänge zum geraden und zum Triolenraster, `MiGridAt` entscheidet.

## Speicher (seit 2.1.3)

- Der Kernel verschiebt nur ungesperrte Blöcke. Jeder Codeblock auf dem
  Aufrufweg ist gesperrt und zerteilt den Heap. Ruft Notensatz grobj oder
  spline (Schnappschuss, Einfügen), sollen darum nur kleine Segmente auf
  dem Weg liegen: `UndoCode` (nscore.goc), `SnapCode` (nfile.goc),
  `ChangeCode` (notensat.goc), `GfxTransCode` (ngrobj.goc).
- Große statische Felder gehören nicht in den festen Datenblock. Der
  Klang rechnet in einem auslagerbaren Block (`SynthMem`, nsound.goc).
- Der Zustand der Grafikschicht liegt in `GfxState` im Hauptmodul, daher
  darf `ngrobj.goc` eigene Segmente haben (anders als in 2.0 vermutet).

## Ansicht beim Rückgängig (seit 2.1.4)

- `UndoMark`/`UndoPlace` (nscore.goc) vergleichen die Noten vor und nach
  dem Einlesen eines Schnappschusses, setzen den Cursor an die geänderte
  Stelle und melden mit `undoKeepView` an `Changed`, ob gerollt werden darf.

## Weitere Strophen (seit 2.2)

- `nverse.goc` (Ressource `VerseCode`): `VersesSplit` zerlegt den Text an
  Leerzeilen, `VersesArrange` legt die Rahmen nebeneinander bzw. in Reihen,
  `VersesPlace` setzt den Block unter das letzte System.
- Die Rahmen sind gewöhnliche Textobjekte der Grafikschicht
  (`GfxAddVerse`), daher gelten Verschieben, Drucken, Speichern und
  Rückgängig ohne eigenen Code. `GfxLowest` findet den freien Platz.

## Akkorde und Wiederholungen (seit 2.3)

- `nmarks.goc`: Das früher freie Byte `NEvent.NE_mark` ist die Nummer eines
  Eintrags (`Mark`: Akkord, Taktzeichen `MB_...`) in einer Tabelle mit
  höchstens 255 verschiedenen Einträgen. Taktzeichen gelten für den Takt, in
  dem die Note beginnt.
- Satz: `MarksToColumns` legt die Zeichen in `Col.CO_flags` des Taktstrichs,
  `ChordSpacing` macht Platz zwischen Akkorden, `MarksRoom` darüber.
- Ablauf: `PlanBuild` zerlegt die Partitur in Stücke (`playSegs`), denen
  `BuildPlay`, `PlayTicks` und `WriteMidi` folgen.
- Datei: Im Dokument steht die Tabelle hinter der Partitur (Kennung "MK"),
  in der *.NOT-Datei im Kartenblock des VM-Anhangs (`NotMap.marks`), in der
  MIDI-Datei im Block 7D "NM". Ältere Fassungen überlesen alle drei.

## Schleife (seit 2.4)

- `Score/nloop.goc` (Ressource `LoopCode`) hält nur die Zeitspanne ganzer
  Takte (`g_loopFrom`, `g_loopTo`), nichts davon steht in der Datei.
- Auslöser ist das Ende des Auswahlrahmens in `ngrobj.goc`, wenn er keine
  Grafik umschließt (`LoopDrag`).
- `LoopDraw()` malt den Streifen in `MSG_VIS_DRAW` gleich nach dem Blatt,
  nicht in `DrawPage`; darum ist er nie im Druck.
- `BuildPlay(from, to)` baut einen Durchgang (`PlanRange`). `SequenceTick`
  stellt am Ende die Startzeit um einen Durchgang weiter und nimmt den Rest
  unter einem Uhr-Tick mit, damit der Takt nicht wegläuft.

## Vortragszeichen (seit 2.5)

- Ein Byte je Eintrag der Zeichentabelle: `Mark.MK_expr` (`MX_...` in
  `Score/nexpr.goh`), bis 2.4 frei. Dateiformat und MIDI-Block „NM“ bleiben.
- `nexpr.goc` (`ExprCode`): Bogenenden suchen, `SlurToggle`, `ExprRoom` (Platz,
  vor `MarksRoom`), `DynStart`/`DynAt` (Anschlagstärke). Bögen sind nur zwei
  Merkmale an Noten, das Ende wird gesucht, nichts muss mitgezählt werden.
- `ndraw.goc` (`SlurCode`): `DrawExpression` nach Hälsen und Balken,
  `DrawDynamics` mit der Grundlinie `Sys.SY_dynamicsY`.
- `PEvent.PE_velocity` trägt die Anschlagstärke; ohne Zeichen wie bisher 90 (MIDI 80).

## Mehrere Noten markieren (2.6)

- Markierung = `selectionAnchor` bis `g_selectedEvent` in `g_curPart`.
  Immer über `SelectNone`, `SelectNote`, `SelectTo` setzen und mit
  `SelectionGet` lesen (`nselect.goc`, Resource `SelectCode`).
- Cursor bewegen: `CursorSave`, ändern, `CursorChanged`. Neu gezeichnet wird
  nur, was sich unterscheidet (`EventsInvalidate`).
- Zwischenablage: `NOTE_FORMAT` (Hersteller 16506, Nr. 2), siehe
  `NoteClipHeader`. Halbe Bögen und Gabeln entfernt `PasteExpr`.
- Maus mit Umschalt: `ngrobj.goc` (`gPressExtend`) ruft `NoteMouseDown` oder
  `NoteDrag`, wenn keine Grafik getroffen oder markiert ist.
- `ShiftedNavKey` macht aus der Ziffernblock-Ziffer wieder Umschalt+Pfeil.

## Zwei Stimmen je Notenzeile (2.7)

- **Part:** Jede Stimme ist eine eigene Folge von Ereignissen. Parts 0–3 sind
  die ersten Stimmen der Notenzeilen 0–3, Parts 4–7 die zweiten
  (`PART_STAFF`, `PART_VOICE`, `VOICE2`, `FOR_EACH_PART` in `ntypes.goh`).
  Ereignisse, Zeiten, Wiedergabe und Rückgängig laufen über Parts; Lage im
  Blatt, Schlüssel und Liedtext über Notenzeilen.
- **`Score/nvoice.goc`** (`VoiceCode`): `VoiceStem` (gilt im Takt die
  Zweistimmigkeit, wohin zeigen die Hälse), `VoiceShifted`,
  `VoiceAccidentals` (Vorzeichen beider Stimmen in Zeitfolge),
  `VoiceSharedRest`; für die Eingabe `VoiceToggle`, `VoiceStep`, `VoiceNext`.
- **Unsichtbare Pausen** (`EF_HIDDEN`) füllen die zweite Stimme bis zu ihrem
  ersten Ton. `g_voiceFillTime` merkt sich die Stelle; geschrieben werden die
  Pausen erst mit der Note (`VoiceReach`, `UndoPush`, `VoiceReachWrite`).
- **Datei:** Im Speicherblock folgt nach den Zeichen ein Abschnitt
  `VOICES_TAG`, in der `*.NOT`-Datei je Stimme ein VM-Block (`NotMap.voices`).
  Ältere Fassungen überlesen beides.
- **MIDI:** Spuren hinter den Notenzeilen, gekennzeichnet mit dem Block
  7D „NV“ und der Notenzeile. „NM“ nennt den Part statt der Zeile.
- **Grafik anordnen:** `MoveInDepth` und `MoveToLayer` in `ngrobj.goc`.
- **Zwischendatei `NSNOTTMP`:** immer mit `VMOpen` anlegen; `VMOpen` lehnt
  Dateien aus `FileCreate` ab (kein GEOS-Kopf bzw. nicht vom Typ `GFT_VM`).

## Staccato, Akzent, Fermate (2.8)

- `EF_STACC` und `EF_ACCENT` stehen in `NEvent.NE_flags`, nicht in der Tabelle der
  Zeichen (die hat nur 255 Plätze). Seite: `ArticAbove`, Platz: `StaffExtent`,
  Zeichnen und Rand für Bögen: `DrawArtic`.
- Klang: `NoteVelocity`, `NoteEnd` (beide `nexpr.goc`), benutzt von `PlayStaff`
  und `WriteMidi`.
- **Fermaten:** `HoldsBuild` sammelt sie im Ablauf (`g_playSegs`).
  `HoldShift` rechnet Ablaufzeit in Spielzeit um, `HoldUnshift` zurück (für die
  grüne Note).
- **MIDI-Block 7D „NA“** (`WriteMidiArtics`): Spur, Part, Merkmale, Partiturzeit,
  Zeit und Ende im Ablauf. `MiArticLength` verlängert die Töne vor `MiFold`,
  `MiArticFlags` setzt danach die Merkmale.

## Leiste links neben den Noten (2.9)

- `NMainArea` ordnet `NLeftBar` und `NDisplayGroup` nebeneinander an (wie
  GeoDraw und IconEd). Die eigenen Werkzeuglisten haben
  `HINT_SAME_ORIENTATION_AS_PARENT` und stehen links darum senkrecht.
- **`toolLayout` in der GEOS.INI:** `GenToolControl` liest so viele Leisten,
  wie `NToolboxList` hat, ohne die Länge zu prüfen. Kommt eine Leiste dazu:
  ans Ende der Liste, `NUM_TOOLBARS` erhöhen; `ToolLayoutUpdate` ergänzt den
  gespeicherten Eintrag. `showBars` heißt jetzt `showBars2`.

## Takt- und Tonartwechsel (2.10)

- **`Score/nmeter.goc`** (`MeterCode`): `g_changes` speichert je Wechsel die
  Taktnummer (6 Byte), `ChangesResolve` berechnet daraus Abschnitte mit ihrer
  Zeit (`g_regions`, Nr. 0 = Angaben aus `ScoreHdr`). Es läuft am Anfang von
  `Layout` und nach jeder Änderung.
- Alle Fragen nach Takten gehen über `MeasureStart`, `NextBar`, `MeasureNumber`,
  `MeasureTime`, nach der Tonart über `KeyAt(Zeit)`. Mit `MeasureTicks()`
  darf man keine Takte mehr zählen: Das ist nur die Länge am Anfang.
- **Satz:** `ChangeWidth(t)` ist der Platz hinter dem Strich bei `t`. Endet
  dort die Zeile, geht er rechts ab (`tail` in `Layout`), und die nächste
  zeigt den Wechsel im Kopf (`HeaderMeter`, `HeaderWidth`).
- **Datei:** Abschnitt `CH` ganz am Ende (`CHANGES_TAG`), in `*.NOT` zwei
  Felder am Ende von `NotMap`. Ältere Fassungen überlesen beides.
- **MIDI:** `WriteTimeline` ordnet Tempo (Fermaten), Taktart und Tonart in Spur 0
  nach der Zeit im Ablauf. Block 7D `NC` enthält die Tabelle für den eigenen
  Import; `MiChanges` wertet sonst FF 58 und FF 59 aus.

## Mitwandernde Wechsel, Liedtext je Stimme, Gabeltasten (2.11)

- **Wechsel:** Wer in einer Stimme einfügt, löscht oder Notenwerte ändert,
  ruft vorher `ChangesFollowStart` und `ChangesFollow` auf (`InsertEvent`,
  `EventsInsert`, `EventsRemove`, `EventsSetFlags`). Gemerkt wird je Wechsel,
  wie weit seine Note vom Taktanfang entfernt ist (`FO_offset`) und was davor
  noch fehlt (`FO_removed`). Beides steht nicht in der Datei.
- **Liedtext:** `g_lyricsHandle`, `g_lyricsLength`, `g_lockedLyrics`,
  `g_verseCount` und `Sys.SY_lyricsY` zählen jetzt in Parts. Ob unter einer Zeile Text
  steht, sagt `STAFF_LYRICS(s)`. Datei: Abschnitt `L2` (`LYRICS_TAG`) am Ende,
  in `*.NOT` zwei Felder am Ende von `NotMap`, in MIDI der Block `NL` in der
  Spur der zweiten Stimme.
- **Gabeln:** `HairRange` in `nexpr.goc`.

## Werkzeuge in der Steuerung der Bibliothek (2.12)

- `NGToolControl` (`NGToolControlClass`, Unterklasse von
  `GrObjToolControlClass`) ist die einzige Werkzeugwahl. Die Gruppen
  „Basiswerkzeuge“ und „Zeichenwerkzeuge“ samt `SyncMouseTools` sind entfallen.
- **Warum sie bis 2.11 nichts tat:** Die Steuerung hing nicht im
  Oberflächen-Baum und ihre Ausgabe ging an das Ziel der Anwendung; der Head
  liegt dort nicht. Jetzt hängt sie im Optionen-Menü, und `GCI_output` ist
  `NHead`.
- **Eigene Werkzeuge** nach dem Vorbild von GeoWrite (`EditTextTool` in
  `Appl/GeoWrite/UI/uiMain.ui`): `ATTR_GEN_CONTROL_APP_TOOLBOX_UI` nimmt in GOC
  nur ein Objekt auf (`NToolNote`), darum hängt
  `MSG_GEN_CONTROL_ADD_APP_TOOLBOX_UI` `NToolSong` und `NToolArrow` dazu.
  Herausgenommen werden sie in `MSG_GEN_CONTROL_DESTROY_TOOLBOX_UI` und
  `MSG_META_DETACH`, bevor die Bibliothek die Liste löscht. Im
  Einrichten-Dialog erscheinen solche Werkzeuge nicht einzeln.
- **Ein Werkzeug ist Klasse plus Startdaten.** Note und Gesangstext sind
  `PointerClass`, der Pfeil `LineClass`, jeweils mit eigener Kennung `TOOL_…`.
  `ToolClassOf()`/`ToolOfClass()` rechnen zwischen `MM_…` und dieser Form um.
  Klick auf ein Symbol: Steuerung → `NHead` → `GfxToolChanged` →
  `MSG_NC_SET_MOUSE`. Wechsel aus dem Programm (Esc): `GfxSetTool` → `NHead`.
  Das Symbol markiert die Bibliothek selbst.
- **Nummern in `toolLayout`:** Zwei Gruppen sind weggefallen.
  `ToolLayoutUpdate` rechnet alte Einrichtungen einmal um
  (`toolLayoutFassung = 212`).
