# Notensatz für FreeGEOS

Ein Notensatzprogramm in der Art von Capella oder Forte für FreeGEOS
(PC/GEOS 2.x und neuer). Sie geben Noten mit der Computertastatur oder der
Maus ein, und das Programm setzt sie selbst: Taktstriche, Zeilen- und
Seitenumbruch, Hälse, Fähnchen und Balken, Vorzeichen, Pausen, Hilfslinien,
Haltebögen und Akkorde. Die Seiten lassen sich drucken (DIN A4 oder
A3, hochkant oder quer), die
Partitur als MIDI-Datei speichern, MIDI-Dateien importieren und mit den Klängen des
[Klaviers](https://github.com/JMGeithain/freegeos-klavier) abspielen.

![Menuett](bilder/menuett.png)

*(Bilder aus dem Prüfstand; in FreeGEOS mit URW Roman und URW Sans)*

[Am Bildschirm](bilder/bildschirm.png) · [Alle meine Entchen](bilder/entchen.png) ·
[Vorzeichen, Pausen, Akkorde](bilder/vorzeichen.png) ·
[Liedtext mit zwei Strophen](bilder/liedtext.png) ·
[Text-Werkzeug mit Platzhaltern](bilder/textwerkzeug.png) ·
[Schriften der Kopfzeilen](bilder/kopfzeilen.png) ·
[Grafik wie in GeoDraw](bilder/grafik.png)

## Installation

**Version 2.0 ist ein Teststand** (Stufe 2: Grafikschicht auf der
PC/GEOS-Bibliothek `grobj.geo`), kein Release; Version 1.4 bleibt die
ausgelieferte Fassung. `grobj.geo` muss in `SYSTEM` vorhanden sein.
`notensat.geo` (oder die Fehlerprüf-Version `notensatec.geo`) aus dem Ordner
`fertig` in den Ordner `WORLD` der FreeGEOS-Installation kopieren und im
GeoManager **Notensatz** öffnen. Nur **eine** Sprachfassung in `WORLD`
legen (gleicher Token).

**English version:** `notensen.geo` (error-checking version `notensec.geo`)
in the `fertig` folder is the same program with an English user interface
(menus, dialogs, *Score Setup* with page formats DIN A4/A3 portrait and
landscape and note sizes micro, tiny, small, medium, large). Copy **one**
of the two versions into `WORLD` – both use the same token and the same
document format, so scores can be exchanged freely between them. If both
versions sit in `WORLD`, a double-click on a score opens whichever one
FreeGEOS finds first, which may be the other language; remove the version
you do not want. The About box shows the running language
("Version 2.0 (English)" / "Version 2.0 (Deutsch)", Teststand). Note
entry keeps the German note names (`c d e f g a h`, `b` = B flat). Beispiele zum Öffnen liegen in `beispiele`
(`MENUETT.NOT`, `ENTCHEN.NOT`) – am besten in den Ordner `DOCUMENT`
kopieren.

Für den vollen Klang braucht FreeGEOS eine Soundkarte mit Sample-Wiedergabe
(DOSBox: Sound Blaster 16) und genug Rechenzeit (DOSBox `cycles=max`). Ohne
sie spielt der FM-Synthesizer oder der PC-Lautsprecher (Menü *Klang*).

## Noten eingeben

Die Noten kommen an den **Cursor** (der hellblaue Strich). Der Notenwert gilt
für alle folgenden Noten, bis Sie einen anderen wählen.

| Taste | Wirkung |
|---|---|
| `c d e f g a h` | Note einfügen – in der Oktave, die der vorigen Note am nächsten liegt (wie in Capella); die Tonart gilt gleich (in G-Dur wird aus `f` ein fis) |
| `b` | h mit Be (deutsches B) |
| `C D E …` (Umschalt) | Ton zum Akkord hinzufügen |
| `1 2 4 8 6 3` | Notenwert: ganze, halbe, Viertel, Achtel, Sechzehntel, Zweiunddreißigstel |
| `.` | Punkt an der eben eingegebenen Note an/aus |
| `#` oder `+` / `-` / `=` | Halbton höher (Kreuz) / tiefer (Be) / Auflösungszeichen |
| `t` | Haltebogen zur nächsten Note |
| Leertaste oder `p` | Pause |
| Pfeil ↑ / ↓ | Note eine Stufe höher/tiefer, mit Umschalt eine Oktave |
| Pfeil ← / → | Cursor; mit Umschalt Noten markieren |
| Bild ↑ / Bild ↓ | Notenzeile darüber/darunter (der Cursor bleibt an derselben Stelle im Stück) |
| Pos1 / Ende | Anfang/Ende der Notenzeile |
| Rückschritt / Entf | Note vor bzw. hinter dem Cursor (oder die markierte) löschen |
| Strg+Z | Rückgängig (noch einmal: wiederherstellen) |
| F5 / F6 | Abspielen / ab dem Takt des Cursors abspielen; Esc hält an |

Vorzeichen, Pfeil ↑/↓, Punkt und Haltebogen wirken auf die **markierte** Note,
sonst auf die Note links vom Cursor – also auf die, die Sie gerade getippt
haben: `f #` ergibt fis, `2 a .` eine punktierte Halbe.

**Werkzeuge:** In der Bedienleiste stehen drei Werkzeuge wie in GeoDraw
(Symbole Pfeil, Note, „A“). *Zeiger* – ein Klick auf eine Note markiert sie
(ihr Notenwert lässt sich dann mit den Ziffern oder der Bedienleiste ändern),
ein Klick daneben setzt den Cursor. *Noten setzen* – ein Klick setzt eine
Note der angeklickten Höhe; ein Klick auf eine vorhandene Note fügt den Ton
dem Akkord hinzu. *Text* – Liedtext und Kopfzeilen direkt auf der Seite
schreiben (siehe unten).

![Werkzeuge](icon/werkzeuge.png)

## Partitur einrichten

Menü *Partitur → Partitur einrichten …*: Titel, Untertitel, Texter,
Komponist, Rechte, **Besetzung**
(Violin-, Bass- oder Altschlüssel; Klavier; Duett; Chor mit Sopran, Alt,
Tenor (Violinschlüssel mit 8) und Bass; Melodie und Klavier), **Tonart**
(bis 7 Kreuze oder Be), **Taktart** (1 bis 12 / 2, 4 oder 8), **Auftakt**
(in Achteln), **Tempo**, Klang, **Seitenformat** (DIN A4 hochkant oder
quer, DIN A3 hochkant oder quer) und **Notengröße** (mikro, tiny, klein,
mittel, groß). Format und Größe gehören zur Partitur und werden mit ihr
gespeichert; ältere Partituren ohne Formatangabe sind DIN A4 hochkant.
Beim Wechsel wird die Partitur sofort neu gesetzt.

Titel und Untertitel stehen mittig über den Noten, der Texter links, der
Komponist rechts – so, wie sie eingegeben sind (z. B. „Text: Paul Gerhardt
1653“, „Melodie: Johann Crüger 1647“). Die Rechte stehen klein unten auf der
ersten Seite.

## Liedtext

Menü *Partitur → Liedtext …* öffnet den Text für die Notenzeile mit dem
Cursor. **Jede Zeile ist eine Strophe** (bis zu 6). Die Silben werden der
Reihe nach auf die Noten verteilt; Pausen und angebundene Noten bekommen
keine.

| Eingabe | Bedeutung |
|---|---|
| `Al-le mei-ne Ent-chen` | `-` trennt Silben; dazwischen steht ein Bindestrich |
| `Eh-ren, _ _` | `_` = Note ohne Silbe (Melisma); nach einem Wortende zieht eine Linie bis dorthin |
| `wie~ein` | `~` = Leerzeichen innerhalb einer Silbe (zwei Wörter unter einer Note) |

**Text-Werkzeug:** Klick unter eine Note setzt die Schreibmarke in die
Silbe dieser Note (in der Zeile der angeklickten Strophe; unter der letzten
Strophe beginnt eine neue). Dann tippen:

| Taste | Wirkung |
|---|---|
| Buchstaben | an die Silbe anhängen |
| Leertaste | Wortende, weiter zur nächsten Note |
| `-` | Silbe getrennt (Bindestrich), weiter zur nächsten Note |
| `_` | Note ohne Silbe (Melisma), weiter |
| Rückschritt | Zeichen löschen; am Silbenanfang zurück zur vorigen Note |
| ← → Tab, Pos1/Ende | andere Note |
| ↑ ↓ | andere Strophe |
| Entf / Einfg | Silbe herausnehmen (folgende rücken vor) / leere Silbe einfügen |
| Esc, Eingabe | fertig |

Mit dem Text-Werkzeug erscheinen auch leere Kopfzeilen als graue Platzhalter
(*Titel*, *Untertitel*, *Texter*, *Komponist*, *Rechte*). Ein Klick setzt die
Schreibmarke an die angeklickte Stelle; Pfeile, Pos1/Ende, Rückschritt, Entf
wie in einem Textfeld, ↑ ↓ und Tab wechseln die Zeile. Strg+Z nimmt die
letzte Eingabe zurück. Gedruckt werden die Platzhalter nicht.

**Schrift:** Die Menüs *Schriftart*, *Größe* und *Stil* sind die
GEOS-eigenen Steuerungen wie in GeoWrite (mit *Kleiner*/*Größer* und
*Andere Größe …*) und gelten für den Text, in dem man
zuletzt mit dem Text-Werkzeug war – Titel, Untertitel, Texter, Komponist,
Rechte oder den Liedtext (alle Strophen). Die Schriften werden mit der
Partitur gespeichert; der Satz misst die Silben in der gewählten Schrift.

Weil der Text erst beim Satz verteilt wird, rutscht er beim Einfügen oder
Löschen von Noten einfach mit. Unter jeder Notenzeile kann Text stehen (im
Chor also auch unter Alt, Tenor und Bass); bei mehreren Strophen steht vor der
ersten Silbe die Strophennummer. Der Satz gibt langen Silben mehr Platz.

## Was der Satz kann

- Gleichzeitige Noten aller Notenzeilen stehen genau untereinander; der Platz
  richtet sich nach dem Notenwert (eine Halbe bekommt mehr als ein Achtel)
  und nach Vorzeichen, Punkten, Fähnchen und Sekunden.
- Zeilenumbruch nach ganzen Takten, Blocksatz; Seitenumbruch, Taktnummern am
  Zeilenanfang, Seitenzahlen ab Seite 2, Titel, Untertitel, Texter,
  Komponist, Rechte und Tempoangabe; Liedtext mit Bindestrichen und
  Fortsetzungslinien.
- Halsrichtung nach der Lage zur Mittellinie, Hälse mindestens bis zur
  Mittellinie; Achtel und kürzer werden je Schlag mit Balken verbunden (im
  6/8-Takt je punktierte Viertel), Sechzehntel mit zweitem Balken und
  Stummeln; Fähnchen für einzelne Noten.
- Vorzeichen nach den Regeln: die Tonart gilt, ein Vorzeichen gilt bis zum
  Taktende, danach wird – wo nötig – aufgelöst; gebundene Noten bekommen keins.
  Mehrere Vorzeichen im Akkord werden gestaffelt.
- Akkorde mit Sekunden (Kopf auf der anderen Seite des Halses), Hilfslinien,
  Punkte im Zwischenraum, Haltebögen (auch über die Zeile hinaus).
- Pausen von der ganzen bis zur Zweiunddreißigstel.
- Eine Note, die über den Taktstrich hinausreicht, wird am Bildschirm **rot**
  gezeigt („Takt überfüllt“), gedruckt aber schwarz.
- Bis zu 4 Notenzeilen, 1500 Noten und Pausen je Notenzeile, 30 Seiten
  (bei DIN A3 hochkant 27, weil die Seitenlage am Bildschirm eine
  16-Bit-Zahl ist).

## Drucken, MIDI, Abspielen

- **Drucken** (Menü *Datei*): wie jedes FreeGEOS-Programm, Seitenauswahl
  inklusive. Das Seitenformat der Partitur (Größe und Ausrichtung) wird
  an die Drucksteuerung gemeldet, sodass ihr Dialog gleich das richtige
  Papier zeigt; was im Drucker liegt, bleibt Sache des Druckdialogs.
  Gedruckt wird ohne Cursor und Farben.
- **Als MIDI-Datei speichern …**: Standard-MIDI-Datei, Format 1, 480 Ticks je
  Viertel, Spur 0 mit Tempo, Takt- und Tonart, Titel, Rechten und den
  Kopfzeilen als Text, dann eine Spur je Notenzeile mit dem GM-Programm des
  Klangs und der 1. Strophe als Liedtext (Karaoke-Silben). Gebundene Noten
  klingen durch. Zusätzlich schreibt der Export Notensatz-Blöcke
  (FF 7F, Kennung `NS`/`NL`) mit Kopf und allen Strophen, damit ein
  erneuter Import die Partitur vollständig zurückholt.
- **MIDI-Datei importieren …** (Menü *Datei*, aus PR #5 „Notensatz 1.5:
  MIDI-Datei importieren“, Branch `midi-import-1.5`, Stand `269542c`, auf
  den 2.0-Teststand portiert): Spuren werden Notenzeilen (höchstens 4,
  ohne Schlagzeug auf Kanal 10; eine Klavierspur wird am c′ geteilt),
  Schlüssel nach Lage, Tempo/Taktart/Tonart/Titel/Rechte aus der Datei,
  Auftakt geraten, leere Anfangstakte weg, Raster 1/16 (1/32), Akkorde,
  Pausen, Haltebogen über den Taktstrich, Kreuz/b nach Tonart, Liedtext
  nach Zeit (FF 05, Karaoke FF 01). Mehr als 4 Stimmen oder eine sehr
  lange Datei meldet das Programm. Der Import ersetzt die Partitur im
  offenen Dokument (Rückgängig holt sie zurück) und markiert sie als
  geändert, damit Speichern sie sichert.
- **Abspielen** (Bedienleiste, F5) mit den zwölf Klängen des Klaviers
  (Flügel bis Harfe), Hall und Lautstärke im Menü *Klang*. Die klingenden
  Noten werden grün, die Ansicht rollt mit (nur beim Wechsel in ein
  neues System; die klingende Note wird direkt übermalt, ohne den
  Ausschnitt vorher weiß zu löschen – kein Flackern beim Abspielen,
  neu in 1.3. Überschrift und Kopftexte stehen von Anfang an da).
  Neu in 1.4: PC/GEOS lässt sich auch bei geöffnetem Notensatz
  verlassen (vorher Fehler KR-09).
  Beim Eingeben spielt das
  Programm jede Note kurz an (abschaltbar im Menü *Klang*).

## Grafik wie in GeoDraw

In der Bedienleiste stehen neben Zeiger, Note und Text sieben
Grafik-Werkzeuge: **Linie, Pfeil, Rechteck, abgerundetes Rechteck, Ellipse,
Vieleck, Textrahmen** (Benutzerebene *Profi*). Formen werden mit der Maus
aufgezogen; beim Vieleck setzt jeder Klick einen Punkt, Doppelklick, Eingabe
oder ein Klick auf den ersten Punkt beendet es. Beim Textrahmen zieht man den
Rahmen auf und schreibt (Eingabe = neue Zeile, Esc = fertig); Schriftart,
Größe und Stil kommen aus den Schrift-Menüs.

Die Grafikleiste darunter sieht aus wie in GeoDraw: aufklappende
Bildknöpfe für **Linienstärke** (keine, Haarlinie, 1–6 Punkt) und
**Linienart** (durchgezogen, gestrichelt, gepunktet) mit den Symbolen aus
GeoDraw, dazu **Pfeilspitzen** (ohne, am Ende, am Anfang, beide). Farbe und
Raster kommen aus den **GEOS-Farbsteuerungen** – je eine für die Linie und
für die Fläche, mit Farbtafel, Raster (Rastermasken) und „ungefüllt“;
Raster 0 % heißt keine Linie bzw. keine Fläche. Die Farbsteuerungen stehen
auch im Menü *Grafik* (*Linienfarbe*, *Flächenfarbe*), und unter
*Optionen → Werkzeugleisten einrichten …* lassen sie sich wie in GeoDraw
umsetzen. Alles gilt für die markierten Objekte und für alle neuen.
[Bild](bilder/grafikleiste.png)

Mit dem **Zeiger**: Klick markiert (Umschalt+Klick: dazu), Ziehen
verschiebt, an den Griffen ändert man die Größe, Doppelklick auf einen
Textrahmen bearbeitet den Text. Entf löscht, Pfeiltasten schieben um 1 Punkt
(mit Umschalt 10). Menü **Grafik**: Alle Grafiken markieren, Duplizieren
(Strg+D), Löschen; Nach vorn/hinten, Ganz nach vorn/hinten, *Hinter die
Noten legen* (z. B. farbige Flächen) und *Vor die Noten holen*;
Ausrichten (links, mittig, rechts, oben, mittig, unten); Gruppieren und
Gruppierung aufheben. Alles lässt sich rückgängig machen, wird gedruckt
(farbig, wo der Drucker es kann) und im Dokument gespeichert.

## Bearbeiten, Werkzeugleisten

Das Menü *Bearbeiten* ist die GEOS-Bearbeiten-Steuerung: **Ausschneiden
(Strg+X), Kopieren (Strg+C), Einfügen (Strg+V)**, Löschen, Alles markieren.
Text geht über die GEOS-Zwischenablage, also auch von und zu GeoWrite:
Steht die Schreibmarke in einer Kopfzeile oder einem Textrahmen, wird dort
eingefügt; im Liedtext verteilen sich eingefügte Silben wie beim Tippen
(`Al-le mei-ne`). Kopiert wird der ganze Text dieser Zeile bzw. die
Strophe. Ohne Schreibmarke werden markierte Grafiken kopiert und eingefügt;
eingefügter Text wird dann ein neuer Textrahmen.

In den Eingabefeldern der Dialoge (*Partitur einrichten*, *Liedtext*,
Dateinamen) gehen Strg+X, Strg+C, Strg+V und Strg+A (alles markieren)
ebenfalls.

Oben im Fenster liegt die GEOS-Werkzeugleiste mit den Werkzeugen der
Steuerungen (Datei, Bearbeiten, Drucken, Schriftart, Größe, Stil). Unter
*Optionen → Werkzeugleisten einrichten …* wählt man wie in GeoDraw, welche
Gruppen in der Leiste oder im schwebenden Werkzeugkasten stehen. Die
Notenleiste (Notenwerte, Punkt, Kreuz, b, Auflösungszeichen, Haltebogen,
Pause, Abspielen, Stopp – alles als Bildknöpfe, siehe
[Werkzeuge](icon/werkzeuge.png)) und die Grafikleiste darunter sind Werkzeugkästen: ein Klick
auf einen Notenwert nimmt die Tastatur nicht aus der Partitur – der Cursor
bleibt, wo er war, und man tippt einfach weiter.

## Dateien

Partituren sind **GEOS-Dokumente** wie bei GeoWrite und GeoDraw: Beim Start
erscheint der Dialog *Neu / Vorlage verwenden / Öffnen / Benutzerebene*; das
Menü *Datei* hat Neu, Öffnen, Schließen, Speichern, Speichern unter,
*Zurück zur gespeicherten Fassung*, Vorlagen und was die Dokumentsteuerung
sonst anbietet. Lange Namen, eigenes Dokument-Symbol im GeoManager
(Kennung `NOTD`: kleineres Notenmotiv mit drei Seiten Papier dahinter,
ähnlich dem GeoWrite-Dokument-Symbol, siehe
[Dokument-Symbol](icon/dokument-vorschau.png); auch als Mini-Symbol
15×15 für die Listenansicht, siehe
[Mini-Symbol](icon/dokument-mini-vorschau.png)), automatisches Sichern.
In der Datei steht die Partitur als ein VM-Block (der Inhalt wie unten,
mit vorangestellter Cursorstellung).

**Benutzerebene** (Startdialog oder *Optionen → Benutzerebene …*):
*Einsteiger* sehen Noten, Liedtext, Drucken und MIDI; *Fortgeschrittene*
zusätzlich die Menüs Schriftart, Größe und Stil; *Profis* alles, auch die
Grafik-Werkzeuge.

**Rückgängig** (Strg+Z) geht bis zu 50 Schritte zurück, **Wiederholen**
(Strg+Y) wieder vor – für Noten, Liedtext, Kopfzeilen, Schriften und die
Einstellungen der Partitur. Eine Texteingabe mit dem Text-Werkzeug zählt als
ein Schritt.

Frühere Notensatz-Dateien `*.NOT` holt *Datei → \*.NOT-Datei importieren …*
in das offene Dokument; *Als \*.NOT-Datei exportieren …* schreibt eine. Das
Format: Kennung `NOTSATZ2`, 128 Byte Kopf (Titel, Komponist, Tempo,
Tonart, Takt, Auftakt, Klang, Besetzung, Schlüssel), 256 Byte weitere
Kopfzeilen (Untertitel, Texter, Rechte, Schrift je Textart), dann je
Notenzeile die Zahl der
Ereignisse, die Ereignisse zu je 16 Byte (Notenwert, Punkt, Pause,
Haltebogen, bis zu 6 Töne als Stufe und Alteration), die Länge des
Liedtexts und der Liedtext (Strophen durch Zeilenende getrennt); zum Schluss
die Grafik (Zahl der Objekte, je 28 Byte, dann ihre Texte und Punkte). Ältere
Dateien (`NOTSATZ2` ohne Grafik, `NOTSATZ1` ohne Liedtext) lassen sich weiter
öffnen.

Einstellungen (Klang, Hall, Lautstärke, Ausgabe, Ansicht, Anspielen) stehen
beim nächsten Start wieder da (GEOS.INI, Abschnitt `[Notensatz]`).

## Technik

- **Quelltext:** `notensat.goc` (Klassen, Oberfläche, Eingabe), `nlayout.goh`
  (Satz), `ndraw.goh` (Zeichnen), `nfile.goh` (Dateien, MIDI-Export,
  Abspielen), `nmidi.goh` (MIDI-Import, 1084 Zeilen aus PR #5 – ehrlich:
  das bleibt eine `.goh`-Implementierung und wird nicht vermehrt; neue
  Logik gehört in eigene Module, Kritik von RainerB/Jirka),
  `nsound.goh` (Klangerzeugung aus dem Klavier). Jede Funktion und Methode hat
  einen Kopfkommentar (Zweck, Aufrufer, Parameter, Rückgabe, Vorgehen).
- **Gezeichnet wird in 1/8 Punkt** (GrApplyScale), damit auch der Drucker
  genau genug angesteuert wird; dieselbe Routine zeichnet Bildschirm und
  Druckseite. Weil FreeGEOS Strichstärke und Schriftgröße nicht mit
  GrApplyScale umrechnet, sind Striche gefüllte Flächen (am Bildschirm, wo
  sie nur einen Bildpunkt dick wären, Haarlinien), und Text wird in
  normaler Punktgröße gezeichnet. Alle Notenzeichen sind Vielecke (`tools/gen_glyphs.py` erzeugt
  `nglyph.goh`; Violin- und Bassschlüssel wie im Klavier aus FreeSerif) –
  es wird keine Notenschrift gebraucht.
- **Threads:** Die Partitur gehört dem UI-Thread (Satz, Zeichnen, Eingabe,
  Drucken, Abspielen); der Prozess-Thread mischt den Klang und zeigt die
  Datei-Dialoge.
- **Kennung** NOTS mit Hersteller-ID 16506.
- **Prüfstand** (`test/`): macht aus dem GEOS-Quelltext reines C und prüft mit
  gcc Eingabe, Oktavwahl, Takte, Maus, Rückgängig, Speichern/Laden, MIDI
  (`midi_check.py` mit mido) und Abspielen; `render.py` malt die Seiten mit
  cairo als PNG.

## Bauen

Mit dem FreeGEOS-SDK (bluewaysw/pcgeos, CI-latest) und Open Watcom 2:

```
cp -r Notensatz $LOCAL_ROOT/Appl/Notensatz
cd $LOCAL_ROOT/Appl/Notensatz
mkmf && pmake depend
pmake notensat.geo notensatec.geo
```

Die englische Fassung entsteht aus demselben Quelltext mit dem
Sprachschalter `NS_LANG_EN` (Ordner `NotensatzEN` mit eigener `local.mk`
und `notensen.gp`):

```
mkdir -p $LOCAL_ROOT/Appl/NotensatzEN
cp Notensatz/*.goc Notensatz/*.goh $LOCAL_ROOT/Appl/NotensatzEN/
cp NotensatzEN/local.mk NotensatzEN/notensen.gp $LOCAL_ROOT/Appl/NotensatzEN/
cd $LOCAL_ROOT/Appl/NotensatzEN
mkmf && pmake depend
pmake notensen.geo notensenec.geo
```

Die EC-Fassung heißt im Bauordner `notensenec.geo` und wird als
`notensec.geo` ausgeliefert (8.3-Dateiname).

GitHub Actions baut bei jedem Push (`.github/workflows/bauen.yml`) und lässt
den Prüfstand laufen.

## Noch nicht drin

Zweite Stimme in einer Notenzeile, Triolen, Dynamik und
Vortragszeichen, Wiederholungen, Taktart- oder Tonartwechsel mitten im Stück,
Kopieren und Einfügen von Noten, Transponieren.

---

2026 © Johannes Möller, Syhra · Apache-2.0


## Version 2.0 (Teststand, 21. Dezember 2026)

Stufe 2 stellt die Grafikschicht auf `grobj.geo` um (zwei Ebenen
hinter/vor den Noten, Anfassen-überall aus Prototyp 1c). **Das ist
noch kein Release:** Version 1.4 bleibt ausgeliefert. Attach-
Wettlauf und Transfer-Ursprung sind korrigiert; Ebenenwechsel geht
in Basebox ohne Absturz. Offen bleiben u. a. ausgegrautes Grafik-
Kopieren im Edit-Menü, KR-09 nach Grafik-Undo/Scrollen und beim
Wiederöffnen einer gespeicherten Grafik, Exit-Hänger und zeitweise
graue NC-Ansicht. Zoom ist behoben und in Basebox bewiesen.
Details, Beweisstand und offene Punkte stehen in `ARCHITEKTUR.md`.

**Abspiel-Reparatur (21. Dezember 2026 abends):** Johannes meldete
stockendes Abspielen. Ursache: Jeder Notenwechsel zeichnete beide
grobj-Ebenen zweimal mit, auch leere, und `Ink()` setzte bei jedem
Farbwechsel acht Zeichenwerte zurück. Jetzt wird eine Ebene im
Ausschnitt um die klingende Note nur gezeichnet, wenn ein Objekt
ihn berührt (Objekt-Grenzen werden zwischengespeichert und bei
jeder Grafik-Änderung verworfen), und das Zurücksetzen läuft nur
einmal je Zeichendurchlauf bzw. nach einem grobj-Durchlauf.
Host-Test zählt: Notenwechsel ohne Grafik 0 von 4 Ebenen
gezeichnet, 2 Zurücksetzen (eines je Übermalen), Ausschnitt
42×84 Punkte, nichts weiß gelöscht. In Basebox (Maria-Kopie,
DE und EN) lief das Abspielen mit grüner Note, Kopf sofort
sichtbar, auch mit Linien hinter und vor den Noten. Ob es auf
Johannes' langsamerer Hardware nicht mehr stockt, kann nur sein
Retest zeigen – Basebox ist schneller. Größen: DE `notensat.geo`
127.754, DE EC 161.466, EN `notensen.geo` 127.370, EN EC
161.082 Byte; 0 Compiler-Warnungen (bekannte Glue-Warnungen
`ngrobj_TEXT`/Fixed Size bleiben).

Danke an Wilfried, Falk und Hubert sowie an Rainer (RainerB) und
Jirka Kunze für Kritik an `.goh`-Implementierungen und
Projektstruktur, die in Stufe 2 aufgenommen wurde.

**MIDI-Import (22. Dezember 2026, Nacht):** Auf Johannes' Freigabe
wurde PR #5 geholt, gebaut und in Basebox geprüft und dann auf
diesen 2.0-Teststand portiert – **ohne Upload**, `main` unverändert,
1.4 bleibt ausgeliefert. Johannes hatte in 1.5 einmal einen KR-09
beim Speichern einer importierten Partitur (Datei nicht mehr
bekannt); mit einer anderen MIDI-Datei gingen Speichern und
Wiederöffnen. In Basebox war der KR-09 **nicht reproduzierbar**:
1.5 importierte `MENUETT.MID` und eine aus Maria exportierte
MIDI-Datei und speicherte danach ohne Absturz (Dokument, `*.NOT`-
Export und MIDI speichern). Eingegrenzt und gehärtet wurde deshalb
nach Code-Audit, als Hypothese bis zu Johannes' Retest auf seiner
Hardware: Der Import geht jetzt an das offene Dokumentobjekt
(`curDoc`) statt an die Vorlage, ein unmöglicher Auftakt aus der
Datei wird in `HdrCheck` verworfen statt im Kopf stehen zu bleiben,
ein fehlgeschlagener Arbeitsspeicher beim Import lässt keine alten
Zeiger stehen, und der Import meldet die Partitur ausdrücklich als
geändert (sauberer Schnappschuss samt Grafik-Ebenen). Bewiesen ist
nur: DE/EN NC/EC bauen mit 0 Compiler-Warnungen, Host-Prüfstand
0 Fehler (Szenario 18 aus PR #5 plus Speichern-nach-Import und
Auftakt-Check), Basebox 2.0 importiert MENUETT, Maria-MIDI und eine
fremde Datei mit 6 Stimmen (Warnung, 4 übernommen), speichert,
schließt, öffnet wieder und spielt das Menuett ab. Offen: In einer
langen Basebox-Sitzung mit mehreren Importen/Speichern kam einmal
KR-16 (konventioneller Speicher voll) mit grauer Ansicht; frisch
gestartet ging derselbe Import. Ob das ein Leck oder nur knapper
Speicher ist, ist nicht geklärt – bitte im Retest darauf achten.
Größen jetzt: DE `notensat.geo` 139.284, DE EC 178.888,
EN `notensen.geo` 138.836, EN EC 178.440 Byte.

**Fehlerfix nach Johannes' Retest (22. Dezember 2026):** Johannes
meldete drei Fehler im 2.0-Teststand: Die Ansicht sprang beim
Anlegen und Löschen eines Grafikobjekts ans Ende der Partitur, eine
Markierung war kurz sichtbar und dann weg (Entf löschte nicht), und
das Abspielen holperte mehrstimmig mehr als in 1.4/1.5. Ursachen
und Fixes:

- **Ansichtssprung:** `Changed()` rollte bei jeder Änderung zum
  Noten-Cursor, auch bei Grafik-Meldungen; dazu meldete `Relayout()`
  die Dokumentgrenzen bei jeder Änderung neu und `GfxSetBounds()`
  setzte Body-Grenzen bei jedem Durchlauf. Jetzt rollt `Changed()`
  nur noch bei normaler Notenarbeit (nicht bei Grafik-Meldung,
  Grafik-Werkzeug oder Markierung), und Grenzen werden nur bei
  echter Änderung gemeldet/gesetzt.
- **Markierung/Entf:** Die Bodies zeichnen in dieser Ansicht nicht
  selbst; das Neuzeichnen malte die Ellipse ohne Griffe neu, und
  Entf kam bei Fokus auf Ansicht/Inhalt nie bei der Bibliothek an
  (der alte `GfxKey()` schluckte sogar jede Taste). Jetzt malt
  `NScore` eigene Griff-Quadrate (weiß mit schwarzem Rand, Größe
  folgt dem Zoom) als letzte Schicht, und Entf/Rückschritt, Pfeile
  und Esc werden auch im Inhaltspfad als Grafik-Tasten behandelt;
  F5 und Notennamen bleiben frei. Anfassen-überall und
  Klick-Auswahl über beide Ebenen (Prototyp 1c) bleiben erhalten.
- **Abspiel-Holpern:** `SeqTick()` malte synchron je Stimme zweimal,
  und jeder Ausschnitt zeichnete das ganze System mit allen Stimmen
  und Strophen neu – bei Maria bis zu 8 System-Durchläufe je
  Notenwechsel. Jetzt werden alle geänderten Stimmen eines Ticks in
  einem gemeinsamen Ausschnitt je System übermalt, Liedtext,
  Schlüssel/Tonart/Taktart und Taktnummer bleiben im
  Abspiel-Ausschnitt weg (sie stehen schon da, nichts wird weiß
  gelöscht), Nachbar-Ereignisse werden nur im Ausschnitt gemalt, und
  eine große Grafik wird nur im kleinen Ausschnitt gerastert.
  Gerollt wird nur bei Systemwechsel, die Tonzeiten kommen weiter
  aus der absoluten Uhr.

Bewiesen ist nur hier: Host-Prüfstand 0 Fehler (neuer Abschnitt 19:
kein Cursor-Rollen bei Grafik, Griffe im Zeichnen, Entf/F5/Esc,
4 Stimmen zugleich 8 statt 32 Zeichenbefehle, 0 weiß gelöscht,
große Ellipse 1 von 2 Ebenen in 80×304 Punkten), DE/EN NC/EC mit
0 Compiler-Warnungen gebaut, in Basebox mit Maria-Kopie Ellipse/
Rechteck/Linie ohne Ansichtssprung angelegt, markiert (Griffe
bleiben), mit Entf ohne Sprung gelöscht, hinter die Noten gelegt,
F5 mehrstimmig mit grünen Noten, MIDI-Export/-Import, Speichern/
Wiederöffnen, EN öffnen/Menüs/F5/Grafik, DE-EC Rauchtest und
PC/GEOS sauber zu DOS verlassen. **Ob das Abspielen auf Johannes'
Hardware nicht mehr holpert, zeigt nur sein Retest** – Basebox ist
schneller. Größen jetzt: DE `notensat.geo` 141.308, DE EC 181.556,
EN `notensen.geo` 140.860, EN EC 181.108 Byte. Nichts hochgeladen,
`main` unverändert, 1.4 bleibt ausgeliefert.
