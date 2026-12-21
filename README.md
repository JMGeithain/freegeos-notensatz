# Notensatz für FreeGEOS

Ein Notensatzprogramm in der Art von Capella oder Forte für FreeGEOS
(PC/GEOS 2.x und neuer). Sie geben Noten mit der Computertastatur oder der
Maus ein, und das Programm setzt sie selbst: Taktstriche, Zeilen- und
Seitenumbruch, Hälse, Fähnchen und Balken, Vorzeichen, Pausen, Hilfslinien,
Haltebögen und Akkorde. Die Seiten lassen sich drucken (DIN A4 oder
A3, hochkant oder quer), die
Partitur als MIDI-Datei speichern und mit den Klängen des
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

`notensat.geo` (oder die Fehlerprüf-Version `notensatec.geo`) aus dem Ordner
`fertig` bzw. aus dem Download *notensatz-geo* unter Actions → *Bauen* in den
Ordner `WORLD` der FreeGEOS-Installation kopieren und im GeoManager
**Notensatz** öffnen.

**English version:** `notensen.geo` (error-checking version `notensec.geo`)
in the `fertig` folder is the same program with an English user interface
(menus, dialogs, *Score Setup* with page formats DIN A4/A3 portrait and
landscape and note sizes micro, tiny, small, medium, large). Copy **one**
of the two versions into `WORLD` – both use the same token and the same
document format, so scores can be exchanged freely between them. If both
versions sit in `WORLD`, a double-click on a score opens whichever one
FreeGEOS finds first, which may be the other language; remove the version
you do not want. The About box shows the running language
("Version 1.5 (English)" / "Version 1.5 (Deutsch)"). Note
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
  klingen durch.
- **Abspielen** (Bedienleiste, F5) mit den zwölf Klängen des Klaviers
  (Flügel bis Harfe), Hall und Lautstärke im Menü *Klang*. Die klingenden
  Noten werden grün, die Ansicht rollt mit (nur beim Wechsel in ein
  neues System; die klingende Note wird direkt übermalt, ohne den
  Ausschnitt vorher weiß zu löschen – kein Flackern beim Abspielen,
  neu in 1.3. Überschrift und Kopftexte stehen von Anfang an da).
  Neu in 1.4: PC/GEOS lässt sich auch bei geöffnetem Notensatz
  verlassen (vorher Fehler KR-09).
  Neu in 1.5: *MIDI-Datei importieren* (siehe unten bei den Dateien).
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

**MIDI-Datei importieren** (Menü *Datei*) macht aus einer MIDI-Datei eine
Partitur: jede Spur eine Notenzeile (höchstens vier, ohne Schlagzeug; eine
einzelne Klavierspur wird am c' geteilt), Tempo, Taktart, Tonart, Titel und
Rechte aus der Datei, Auftakt geraten, Töne auf Sechzehntel gerundet,
Akkorde, Pausen und Haltebögen über den Taktstrich, Liedtext auch aus
Karaoke-Dateien. Eigene MIDI-Dateien enthalten zusätzlich einen
Notensatz-Block (FF 7F) und kommen vollständig zurück.

## Technik

- **Quelltext:** `notensat.goc` (Klassen, Oberfläche, Eingabe), `nlayout.goh`
  (Satz), `ndraw.goh` (Zeichnen), `nfile.goh` (Dateien, MIDI, Abspielen),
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
MIDI-Dateien öffnen, Kopieren und Einfügen, Transponieren.

---

2026 © Johannes Möller, Syhra · Apache-2.0
