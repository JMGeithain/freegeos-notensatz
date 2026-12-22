# Notensatz 2.0 – Architektur (Teststand, 21. Dezember 2026)

> **Ehrlicher Stand:** Stufe 2 (Grafikschicht auf `grobj.geo`) ist
> gebaut und in Basebox teilweise bewiesen, aber **nicht fertig**.
> Version 1.4 bleibt die ausgelieferte Fassung. Dieses Paket ist ein
> Teststand, kein Release. Offene Fehler stehen unten.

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

## Module

- `Notensatz/notensat.goc` – Hauptprogramm, Oberfläche, Menüs.
- `Notensatz/ngrobj.goc` / `ngrobj.goh` – Grafikschicht (Klassen,
  Bodies, Ebenen, Werkzeuge, Transfer). Implementierung im `.goc`,
  Schnittstelle im `.goh` (Anmerkung von RainerB und Jirka Kunze).
- `Notensatz/ngrobjtr.asm` – kleine Assembler-Brücke für
  `MSG_GB_CREATE_GROBJ_TRANSFER_FORMAT` (falsche C-Signatur in
  `grobj.goh`), nach dem Muster von VConvert.
- `Notensatz/ntypes.goh` – gemeinsame Typen, u. a. das alte
  Grafikformat für den Konverter.
- `nlayout.goh`, `ndraw.goh`, `nfile.goh`, `nclip.goh`,
  `nsound.goh` – Satz, Zeichnen, Dateien/Undo, Zwischenablage, Klang.
  Die alte eigene Grafik (`ngfx.goh`) ist entfernt.
- `NotensatzEN/` – englische Fassung, gleicher Token. **Nur eine
  Sprachfassung darf in `WORLD` liegen.**
- `platform geos201` in der `.gp`-Datei (Hinweis von RainerB zu
  BBX 4.13).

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

- `Notensatz/nmidi.goh` ist die 1084-zeilige `.goh`-Implementierung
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
