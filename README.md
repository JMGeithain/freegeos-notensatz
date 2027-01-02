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

**Version 2.17** (Capella importieren, MusicXML speichern und importieren; seit 2.14: eine Fassung, Übersetzung mit ResEdit; seit 2.13: Quelltext geordnet; seit 2.12: Werkzeuge in einer Gruppe wie in GeoDraw, dazu Drehen, Bogen, Kurve, Spline; seit 2.11: Liedtext für beide Stimmen, Gabeln mit < und >, Wechsel wandern mit; seit 2.10: Takt- und Tonartwechsel mitten im Stück; seit 2.9: Werkzeugleiste links neben den Noten; seit 2.8: Staccato, Akzente, gehaltene Fermaten; seit 2.7: zwei Stimmen je Notenzeile; seit 2.6: mehrere Noten markieren, kopieren, verschieben; seit 2.5: Bindebögen, Fermaten, Lautstärkezeichen; seit 2.4: Schleife zum Üben; seit 2.3.1: Markierung hinter den Noten, Quelltext geordnet; seit 2.3: Akkordsymbole und Wiederholungszeichen; seit 2.2: weitere Strophen frei unter den Noten; seit 2.1.4: Ansicht bleibt beim Rückgängig stehen; seit 2.1.3: KR-16 entschärft; seit 2.1.2: Triolen und Transponieren; Korrekturen nach Wilfrieds Rückmeldung, siehe
„Version 2.0.2“ und „2.0.3“ unten; 2.0.1 war der Musterumbau:
Implementierungen in eigenen `.goc`-Modulen statt in `.goh`-Dateien,
sprechende Variablennamen; Stufe 2: Grafikschicht auf der PC/GEOS-Bibliothek
`grobj.geo`, dazu MIDI-Import und lange Partituren in Seiten-Spalten).
`grobj.geo` muss in `SYSTEM` vorhanden sein.
Aus dem Ordner `fertig/deutsch` zwei Dateien kopieren und im GeoManager
**Notensatz** öffnen:

- `NOTENSAT.GEO` in den Ordner `WORLD` der FreeGEOS-Installation
- `NSHELP.000` (Hilfe) in den Ordner `USERDATA\HELP`

Beide heißen seit 2.14 in jeder Sprache gleich und ersetzen die vorigen; eine
alte `NOTENSEN.GEO` oder `NSHILFE.000` kann weg. Geöffnet wird die
Hilfe mit dem Fragezeichen oben im Fenster oder mit F1, in den
Dialogen mit dem Knopf „?“ (Partitur einrichten, Liedtext,
Benutzerebene, Werkzeugleisten, Importieren/Exportieren/MIDI).
Die Themenliste auf der ersten Hilfeseite ist verlinkt. Die Texte stehen in
`hilfe/notensatz-de.txt` und `hilfe/notensatz-en.txt`, daraus baut
`tools/hilfe.py` die Hilfedateien. Ergänzungen bitte dort eintragen;
`tools/hilfe_ergaenzen.py` ist damit überholt.

![Hilfe](bilder/hilfe-de-toc.png)

**English version:** copy `NOTENSAT.GEO` into `WORLD` and `NSHELP.000` into
`USERDATA\HELP`, both from `fertig/english` (`notensatec.geo` is the
error-checking version). It is the same program with an English user interface
and the same document format, so scores can be exchanged freely. Note entry
keeps the German note names (`c d e f g a h`, `b` = B flat). Beispiele zum Öffnen liegen in `beispiele`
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
| `r` | Triole an/aus (siehe unten) |
| Leertaste oder `p` | Pause |
| Pfeil ↑ / ↓ | Note eine Stufe höher/tiefer, mit Umschalt eine Oktave |
| Pfeil ← / → | Cursor; mit Umschalt mehrere Noten markieren (auch Pos1, Ende) |
| Bild ↑ / Bild ↓ | Notenzeile oder Stimme darüber/darunter (der Cursor bleibt an derselben Stelle im Stück) |
| z | zwischen erster und zweiter Stimme der Notenzeile wechseln |
| u | Pause der zweiten Stimme unsichtbar / sichtbar |
| Pos1 / Ende | Anfang/Ende der Notenzeile |
| Rückschritt / Entf | Note vor bzw. hinter dem Cursor (oder die markierte) löschen |
| Strg+Z | Rückgängig (noch einmal: wiederherstellen) |
| F5 / F6 | Abspielen / ab dem Takt des Cursors abspielen; Esc hält an |
| s | Bindebogen: an der ersten Note beginnen, an der letzten beenden; unter einem Bogen: entfernen |
| i | Staccato an / aus |
| y | Akzent an / aus (> nur bei einer einzelnen Note) |
| < und > | markierte Noten lauter / leiser werden (Gabel) |
| v | Vortragszeichen: Staccato, Akzent, Fermate, Lautstärke, lauter/leiser werden |
| l | Takt als Schleife markieren; F5 spielt sie immer wieder, Esc hebt sie auf |

Vorzeichen, Pfeil ↑/↓, Punkt und Haltebogen wirken auf die **markierte** Note,
sonst auf die Note links vom Cursor – also auf die, die Sie gerade getippt
haben: `f #` ergibt fis, `2 a .` eine punktierte Halbe.

**Werkzeuge:** In der Bedienleiste stehen drei Werkzeuge wie in GeoDraw
(Symbole Pfeil, Note, „La“). *Zeiger* – ein Klick auf eine Note markiert sie
(ihr Notenwert lässt sich dann mit den Ziffern oder der Bedienleiste ändern),
ein Klick daneben setzt den Cursor. *Noten setzen* – ein Klick setzt eine
Note der angeklickten Höhe; ein Klick auf eine vorhandene Note fügt den Ton
dem Akkord hinzu. *Text* – Liedtext und Kopfzeilen direkt auf der Seite
schreiben (siehe unten).

![Werkzeuge](icon/werkzeuge.png)

## Triolen

`r`, der Knopf mit der 3 in der Notenleiste oder *Bearbeiten → Triole*
schaltet die Triole ein; alle folgenden Noten und Pausen sind Triolennoten,
bis Sie wieder `r` drücken: `8 r c d e r 4 g`. Die Statuszeile zeigt
„Triole“. Es geht mit allen Notenwerten, auch gemischt (Viertel und Achtel,
Achtel und zwei Sechzehntel und Achtel).

Ist eine Note **markiert**, macht `r` sie und die folgenden zur Triole; bei
einer Triolennote wird die ganze Triole wieder aufgelöst. Die 3 steht am
Balken, sonst mit Klammer, bei Zeilen mit Liedtext immer oben. Eine rote 3
heißt: Die Triole ist noch nicht vollständig (gedruckt wird sie schwarz).

![Triolen](bilder/triolen.png)

Abspielen, MIDI-Export und MIDI-Import kennen Triolen. **Achtung:** Ältere
Versionen (bis 2.0) öffnen solche Partituren, behandeln die Triolen aber als
gewöhnliche Noten.

## Transponieren

*Partitur → Transponieren …*: Intervall (kleine Sekunde bis Oktave),
Richtung und Umfang wählen. *Ganze Partitur* versetzt alle Notenzeilen und
die Tonart; kämen mehr als sechs Vorzeichen heraus, wird enharmonisch
verwechselt (Des- statt Cis-Dur). *Nur Notenzeile mit dem Cursor* lässt die
Tonart stehen und setzt Vorzeichen vor die Noten – praktisch, um eine Stimme
zu oktavieren. Würde ein Ton zu hoch oder zu tief, bleibt alles unverändert.
Strg+Z nimmt es in einem Schritt zurück.

## Zwei Stimmen in einer Notenzeile

Einen Takt der ersten Stimme eingeben, **Z** drücken (oder *Partitur → Erste /
zweite Stimme*): Der Cursor wird violett und steht am Anfang dieses Takts, die
nächsten Noten gehören zur zweiten Stimme. Noch einmal Z führt zurück. Hälse,
Bögen, Triolen und Fermaten der ersten Stimme stehen dann oben, die der zweiten
unten; Pausen rücken auf ihre Seite. Takte ohne zweite Stimme sehen aus wie
immer.

![Sopran und Alt, Tenor und Bass](bilder/zwei-stimmen.png)

Die zweite Stimme darf mitten im Stück beginnen: Cursor in ihr mit Pfeil
links/rechts oder Klick an die Stelle setzen. Die Lücke davor füllen
unsichtbare Pausen (am Bildschirm hellgrau, nicht gedruckt). **U** macht eine
Pause der zweiten Stimme unsichtbar oder wieder sichtbar. Jede
Stimme kann eigenen Liedtext haben (ab 2.11). Zum Ansehen: `beispiele/NUNDANK.MID` importieren.

## Partitur einrichten

Menü *Partitur → Partitur einrichten …*: Titel, Untertitel, Texter,
Komponist, Rechte, **Besetzung**
(Violin-, Bass- oder Altschlüssel; Klavier; Duett; Chor mit Sopran, Alt,
Tenor (Violinschlüssel mit 8) und Bass; Melodie und Klavier), **Tonart**
(bis 7 Kreuze oder Be), **Taktart** (1 bis 12 / 2, 4 oder 8), **Auftakt**
(Auswahl nach Notenwerten), **Tempo**, Klang, **Seitenformat** (DIN A4 hochkant oder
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
- Bis zu 4 Notenzeilen, 1500 Noten und Pausen je Notenzeile, 200 Seiten.
  Weil die Seitenlage am Bildschirm eine 16-Bit-Zahl ist, stehen lange
  Partituren in mehreren Seiten-Spalten nebeneinander (A4 hochkant 38
  Seiten je Spalte, A3 hochkant 27); die Statuszeile sagt dann „Seiten
  in N Spalten nebeneinander“. Gedruckt wird Seite für Seite wie bisher.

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

Beim Aufziehen gelten die Zusatztasten von GeoDraw: **Umschalt** halten
gibt Quadrat, Kreis oder eine Linie in 45-Grad-Schritten (bei sehr flachem
Ziehen eine waagrechte, bei sehr steilem eine senkrechte), **C** (oder
Komma) zeichnet von der Mitte aus.

**Zwei Ebenen:** Grafik liegt entweder *vor* oder *hinter* den Noten.
Neue Grafik kommt auf die aktive Ebene (Menü *Grafik*, *Aktive Ebene*;
Vorgabe: vor den Noten). Hinten liegen z. B. farbige Flächen, auf denen
die Noten lesbar bleiben, vorn Pfeile, Kreise und Beschriftungen. Mit
*Hinter die Noten legen* / *Vor die Noten holen* wechselt eine markierte
Grafik nachträglich. Der Zeiger findet Grafik auf beiden Ebenen; ein
Auswahlrahmen markiert Grafik einer Ebene, zuerst der aktiven.

Mit dem **Zeiger**: Klick markiert (Umschalt+Klick: dazu), Ziehen neben
allen Objekten umrahmt mehrere, Ziehen eines Objekts
verschiebt, an den Griffen ändert man die Größe, Doppelklick auf einen
Textrahmen bearbeitet den Text. Entf löscht, Pfeiltasten schieben um 1 Punkt
(mit Umschalt 10). Menü **Grafik**: Alle Grafiken markieren, Duplizieren
(Strg+D), Löschen; Nach vorn/hinten (die Noten zählen als eine Stufe), Ganz
nach vorn/hinten (vor bzw. hinter alles, auch die Noten), *Hinter die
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
Gruppen auf welcher Leiste oder im schwebenden Werkzeugkasten stehen.
Zeiger, Note, Gesangstext („La“) und die Grafik-Werkzeuge stehen zusammen in
der Gruppe **Object Tools**, mit den Symbolen aus GeoDraw. Daneben gibt es
vier Gruppen von Notensatz: **Notenwerte** (Notenwerte, Punktiert, Triole),
**Zeichen und Pause** (Kreuz, b, Auflösungszeichen, Haltebogen, Pause),
**Abspielen** (Abspielen, Stopp) und **Linien**. Jede Gruppe lässt sich einzeln
auf eine andere Leiste oder in den schwebenden Werkzeugkasten legen
(*Move Tool Group …*), und ihre Werkzeuge lassen sich einzeln ein- und
ausblenden (*Show/Hide Tools in Group …*); nur Note, „La“ und Pfeil sind immer
dabei. Wird der schwebende Kasten schmaler gezogen, rutschen die Gruppen in
die nächste Zeile. Die Werkzeuge bleiben
dabei aktiv, und der Kasten bleibt vor der Partitur. Die Leisten
heißen dort Obere Werkzeugleiste, Notenleiste, Grafikleiste,
Schwebender Werkzeugkasten und **Links neben den Noten**. Diese ist anfangs
leer; ihre Knöpfe stehen untereinander, bei Platzmangel in zwei Spalten. Mit *Optionen → Einstellungen speichern*
bleibt die Einrichtung wie in GeoWrite erhalten und ist beim nächsten
Start wieder da (Abschnitt `[Notensatz]` der GEOS.INI). Über
*Optionen → Werkzeuge zeigen …* lassen sich die vier festen Leisten ganz ein-
und ausblenden; auch das bleibt erhalten. Die Grafikleiste erscheint
dabei nur auf der Benutzerebene Profi. Die Notenleiste und die
Grafikleiste sind Werkzeugkästen: ein Klick auf einen Notenwert nimmt
die Tastatur nicht aus der Partitur – der Cursor bleibt, wo er war, und
man tippt einfach weiter.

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

- **Quelltext** in Ordnern: `Main` (Hauptprogramm), `Score` (Partitur, Satz,
  Zeichnen, Akkorde), `File` (Dateien, MIDI, Zwischenablage), `Graphic`
  (Grafik auf grobj), `Sound` (Klang), `UI` (Menüs, Dialoge, Texte), `Art`
  (Symbole), `Bridge` (Assembler). Näheres in `ARCHITEKTUR.md`. Jede Funktion
  hat einen Kopfkommentar (Zweck, Aufrufer, Parameter, Rückgabe, Vorgehen).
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
- **nops.goc** rechnet mit Noten (Triolen-Gruppen, Transponieren) – eigenes
  Modul ohne Oberfläche. In der Datei steht je Note nur das Merkmal
  `EF_TRI` (8); die Gruppen ergeben sich aus den Dauern.
- **Kennung** NOTS mit Hersteller-ID 16506.
- **Prüfstand** (`test/`): macht aus dem GEOS-Quelltext reines C und prüft mit
  gcc Eingabe, Oktavwahl, Takte, Maus, Rückgängig, Speichern/Laden, MIDI
  (`midi_check.py` mit mido) und Abspielen; `render.py` malt die Seiten mit
  cairo als PNG.

## Bauen

Mit dem FreeGEOS-SDK (bluewaysw/pcgeos, CI-latest) und Open Watcom 2:

```
cp -r Notensat $LOCAL_ROOT/Appl/Notensat
cd $LOCAL_ROOT/Appl/Notensat
mkmf && pmake depend
pmake notensat.geo notensatec.geo notensat.vm
```

Das ergibt das englische Programm. Das deutsche macht ResEdit daraus:
[Trans/LIESMICH.txt](Trans/LIESMICH.txt).

GitHub Actions baut bei jedem Push (`.github/workflows/bauen.yml`) und lässt
den Prüfstand laufen.

## Noch nicht drin

Mehr als zwei Stimmen je Notenzeile.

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

**Redraw-Fix (22. Dezember 2026, Johannes' Retest):** Ansicht, Griffe,
Entf, Abspielen mit Grafiken dahinter und MIDI Import/Export waren
bestätigt; einziger offener Fehler: Beim Grafik anklicken, duplizieren
oder verschieben baute sich der Bildschirm gefühlt 2–3 mal auf.
Ursache war kein Zeichenfehler, sondern dreifaches Invalidieren
derselben Geste: `ngrobj.goc` invalidierte am Mausende bzw. im Befehl,
dann zeichnete `Changed()` im Gestenende, und der Gestenende-Handler
danach noch einmal (beim Ebenenwechsel viermal, beim Klick auf die
andere Ebene dreimal). Jetzt gilt: genau ein Aufbau je Geste/Befehl,
und zwar am Gestenende — bei geändertem Stand über `Changed()`, sonst
über den Handler; der Klick auf die andere Ebene zeichnet einmal beim
Drücken (Griffe sofort) und merkt sich das (`redrawDone`). Bei reiner
Grafik-Änderung entfällt außerdem der Notensatz-Neubau (`Relayout`),
weil sich keine Note geändert hat. Gemessen im Host-Prüfstand
(Abschnitt 20, Zähler für volle Neuzeichnungen): Duplizieren und
Löschen vorher je 2 im Hauptmodul plus 1 in `ngrobj.goc` = 3 Aufbauten,
Anklicken/Verschieben 1 + 1 = 2, Ebenen-Klick 3; nachher je genau 1
(Ebenen-Klick 1 beim Drücken, 0 am Ende). Dirty-Meldung und
Undo-Schritt beim Duplizieren bleiben geprüft. Bewiesen ist nur hier:
Host 0 Fehler, MIDI-Prüfung in Ordnung, DE/EN NC/EC 0
Compiler-Warnungen (bekannte Glue-Warnungen bleiben), Basebox mit
Maria-Kopie (Original unverändert): Ellipse anklicken (Griffe,
„Grafik: 1 markiert“, Ansicht steht), duplizieren, verschieben,
hinter die Noten, F5 grün, Entf löscht beide, Speichern/Wiederöffnen
mit Ellipsen, Ebenen-Klick mit Status, EN öffnen/Ellipse/Duplicate/
Delete/F5 und PC/GEOS sauber zu DOS verlassen. **Ob der Bildschirm
auf Johannes' langsamerer Hardware jetzt nur einmal aufgebaut wird,
zeigt nur sein Retest** – Basebox ist zu schnell, um die Aufbauten zu
zählen; gezählt wurde im Host-Test. Größen jetzt: DE `notensat.geo`
141.324, DE EC 181.584, EN `notensen.geo` 140.892, EN EC 181.152
Byte. Nichts hochgeladen, `main` unverändert, 1.4 bleibt ausgeliefert.

**KR-16 und Grafik-Menü (22. Dezember 2026, Johannes' Retest):**
Redraw war bestätigt viel besser, keine sonstigen Fehler außer:
30-seitiges Stück, KR-16 „Hauptspeicher unter 640K voll“, Grafik
markiert, GeoWecker parallel, beim Abspielen und Grafik verschieben.
Dazu die Frage, warum im Grafik-Menü „hinter/vor den Noten“ steht.
Umbeschriftet: „Aktive Ebene: hinter den Noten“ / „Aktive Ebene: vor
den Noten“ (EN „Active layer: behind the notes“ / „Active layer: in
front of the notes“) — das ist die Zeichenebene für neue Grafiken;
die markierte Grafik verschieben weiterhin „Hinter die Noten legen“ /
„Vor die Noten holen“. Doppelte Hotkeys beseitigt (u. a. „Grafik
löschen“ jetzt s statt zweimal l).

KR-16 wurde in Basebox reproduziert (erzeugte 30-seitige Partitur,
4 Stimmen × 1200 Viertel, Ellipse, GeoDraw parallel statt GeoWecker,
verschieben, F5, File-Menü: KR-16 mit grauer Ansicht;
`bilder/basebox-kr16-reproduziert.png`). Ursachen, alle gemessen:
Das System-Undo der grobj-Bibliothek zeichnete jede Geste als
Undo-Kette mit Objektkopien auf, obwohl unser eigenes
Schnappschuss-Undo (Strg+Z) gilt und das System-Undo nie abgespielt
wird — die Ketten blieben im Heap. Dazu: Undo-Budget 400 KB je
Stapel, Schnappschuss-Versuch mit Transferketten auch bei Partituren
über der 64-KB-Blockgrenze bei jedem Gestenabschluss, Abspiel-Liste
immer 2 × 56 KB und nach Stopp liegen bleibend, Spalten-Schätzung
zählte alle Ereignisse aller Stimmen (5104 statt 1502 Spalten).
Behoben: System-Undo während jeder Geste ausgeklammert
(`MSG_GEN_PROCESS_UNDO_IGNORE_ACTIONS`, Farbsteuerungen leeren die
Kette), Undo-Budget 96 KB für beide Stapel zusammen, zu großer
Schnappschuss wird vor jeder Belegung abgelehnt und alte
Undo-Schritte dann hergegeben, Verschieben ohne Objektzahl-Änderung
baut keinen Schnappschuss mehr, Abspiel-Liste exakt nach Tonzahl und
nach Stopp frei, Spalten exakt nach verschiedenen Einsatzzeiten
gezählt, Satz-Blöcke nach dem Satz auf Ist-Größe geschrumpft.
Ehrlich: Bei so großer Partitur gibt es dann kein Rückgängig mehr
(Schnappschuss passt nicht in einen 64-KB-Block), aber die Arbeit
geht weiter statt KR-16.

Bewiesen hier: Host 0 Fehler (Abschnitt 21 misst die Speicherwerte),
DE/EN NC/EC 0 Compiler-Warnungen. Basebox: dieselbe Folge, die vorher
KR-16 gab, lief danach auch mit Duplizieren, achtmal Verschieben,
zweimal F5, Entf, File-Menü und Exit ohne KR-16
(`bilder/basebox-kr16-grosse-partitur-parallel.png`); Maria DE
Ellipse/Menü/F5/Speichern/Wiederöffnen, EN nur eine Sprachfassung in
`WORLD`, Graphics-Menü, Ellipse/Duplicate/Delete/F5, PC/GEOS sauber
zu DOS verlassen. **Ob KR-16 auf Johannes' System mit GeoWecker weg
ist, zeigt nur sein Retest** — hier lief GeoDraw parallel (schwerer
als GeoWecker), aber seine Hardware und sein Stück sind der Maßstab.
Größen jetzt: DE `notensat.geo` 142.484, DE EC 183.192, EN
`notensen.geo` 142.052, EN EC 182.760 Byte. Nichts hochgeladen,
`main` unverändert, 1.4 bleibt ausgeliefert.

### KR-16 zweite Runde und Abspielanzeige (22.12.2026)

Johannes bestätigte den Redraw-Fix, meldete aber: 30-seitiges Stück mit
GeoWecker parallel, ein Klick ins Stück → KR-16, Ansicht grau; ohne Wecker
blieb die Abspielanzeige bei ca. einem Drittel stehen (Neustart ein Viertel,
F6 weiter bei drei Vierteln), Musik spielte bis Ende.

Ursachen und Fix, gemessen: Das 96-KB-Budget galt nur für Undo+Redo, der
saubere Stand (bis 65 KB) lag zusätzlich im Heap (bis ca. 161 KB Kopien),
und beim Auffrischen wurde erst belegt, dann getrimmt. Jetzt harte
Gesamtgrenze `SNAP_BYTES` 96 KB für sauberer Stand + Undo + Redo, alte
Schritte werden vor der neuen Belegung hergegeben; bei großer Partitur kann
Rückgängig ehrlich fehlen, bei normaler bleibt es. Ein Klick ohne
Grafiktreffer baute zweimal alle vier Schichten auf (Noten-Klick plus
Gestenende) — jetzt merkt sich die Geste den erledigten Aufbau
(`redrawDone`). Die Abspiel-Liste mischte die Stimmen in einen zweiten
Block in Listengröße (bis 56 KB zusätzlich); jetzt In-place-Merge im selben
Block, und F6 zählt exakt nur den Rest ab Cursor. Der Abspiel-Tick war ein
Dauer-Zeitgeber alle 2 Ticks — auf langsamer Hardware stauen sich dann
Tick-Nachrichten, die Anzeige steht, die Musik läuft über die absolute Uhr
weiter; jetzt Einmal-Zeitgeber mit Wiederanlauf am Tick-Ende, und gerollt
wird nur die Spalte der klingenden Note plus Rand statt voller
Seitenbreite. Einsatzzeiten exakt je Notenzeile statt viermal längste
(Host: 7040 statt 19472 Byte bei 1200+100+100+100 Ereignissen).

Bewiesen hier: Host 0 Fehler (Abschnitt 22: Abspielen 990 Einträge in genau
einer Belegung, geordnet aus vor an, F6 bei 90/100 nur 928 statt 7920 Byte,
Einmal-Zeitgeber, Klick genau ein Aufbau), DE/EN NC/EC 0 Compiler-Warnungen.
Basebox DE: RIESIG.NOT (30 Seiten) mit GeoDraw parallel (GeoWecker gab es im
Testdrive nicht, GeoDraw ist schwerer), Klick ins Stück ohne KR-16
(`bilder/basebox-kr16-klick-parallel.png`), Abspielanzeige folgt und rollt
über System 5 und 13 (`bilder/basebox-abspielen-grosse-partitur.png`), Esc
stoppt, Ellipse/Duplizieren ohne KR-16, Exit mit Verwerfen-Rückfrage,
PC/GEOS sauber zu DOS verlassen. EN: nur `notensen.geo` in `WORLD`,
Maria-Kopie, Graphics-Menü (`bilder/basebox-en-graphics-menu.png`), sauber
zu DOS verlassen. Maria-Originale unverändert (Hash vorher/nachher gleich).
**Ob KR-16 und die stehende Anzeige auf Johannes' System weg sind, zeigt
sein Retest.** Größen jetzt: DE `notensat.geo` 143.628, DE EC 185.020, EN
`notensen.geo` 143.180, EN EC 184.572 Byte. Nichts hochgeladen, `main`
unverändert, 1.4 bleibt ausgeliefert.

### MIDI über 30 Seiten und eigene Werkzeug-Gruppe (22.12.2026)

Johannes bestätigte den KR-16-/Abspiel-Stand („keine Fehler, kein Absturz
mehr“), meldete aber: Beim MIDI-Import hört das Liedblatt nach 30 Seiten
auf, Noten zu schreiben, obwohl die MIDI weitergeht. Dazu der Wunsch,
die eigenen Werkzeuge in „Werkzeugleisten einrichten“ als echte Gruppe
zu definieren, die Einrichtung wie in GeoWrite zu speichern und die
Leisten über „Werkzeuge zeigen“ ein-/auszublenden.

Ursache, an seiner Datei gemessen (nur als Test-Kopie benutzt, nicht im
Paket): Es gingen keine Noten verloren – 4 übernommene Stimmen mit
513/812/1275/495 Ereignissen (Grenze 1500), 102 Takte, 1661 Satzspalten
(Grenze 7000), 101 Systeme (Grenze 300), Abspielliste 6748 Einträge.
Nur der Satz brach ab: `MAXPAGES` 30 und die 16-Bit-Dokumenthöhe
(A4 hoch 38, A3 hoch 27 Seiten) schnitten bei 60 von 101 Systemen ab.
Das Stück braucht 51 Seiten. Fix: Seiten stehen bei Bedarf in Spalten
nebeneinander (erste Spalte wie bisher, Fortsetzung rechts daneben;
alte Seiten und Grafikobjekte bewegen sich beim Wachsen nicht), Grenze
jetzt ehrlich 200 Seiten mit Statuszeilen-Hinweis, Abspielliste bis
8000 Einträge (64.000 Byte, noch ein Heap-Block). Zeichen-, Maus-,
Cursor-, Abspiel-, Druck- und Grafikwege rechnen mit der Spaltenlage;
gezeichnet wird nur die sichtbare Seite.

Eigene Werkzeuge: eigene Steuerung `NNoteControlClass` (GenControl ohne
eigenen Dialog, Vorbild IconEd) mit 10 Merkmalen ohne Lücke, Vorlagen in
eigener Ressource, Notenleiste als Werkzeugkasten in der Leisten-Liste,
*Einstellungen speichern* (`MSG_META_SAVE_OPTIONS` wie GeoWrite) und
*Werkzeuge zeigen* für die drei Leisten. Notenwert-/Punkt-Anzeige wird
im duplizierten Werkzeug-Block synchronisiert, ausgeblendete Werkzeuge
werden nicht angesprochen.

Bewiesen hier: Host 0 Fehler (Abschnitt 23: 44 Seiten/2 Spalten,
Abspielliste 7800, Speichern/Wiederöffnen gleich; Abschnitt 24:
Gruppen-Anmeldung und Leisten-Masken), `midi_check.py` in Ordnung,
DE/EN NC/EC 0 Compiler-Warnungen. Basebox DE mit Kopie seiner
MIDI-Datei: Import mit 4-Stimmen-Warnung, Statuszeile „Seiten in
2 Spalten nebeneinander“, Ende-Taste zu Takt 100 in der zweiten Spalte
(`bilder/basebox-midi-51-seiten-ende.png`), F6 ab Takt 100 bis Ende,
Speichern (53.304 Byte)/Schließen/Wiederöffnen gleich, Grafik kurz.
Werkzeuge: Gruppe „Notensatz-Werkzeuge“ im Einrichten-Dialog
(`bilder/basebox-werkzeugleisten-einrichten.png`), Stopp ausgeblendet
(`bilder/basebox-werkzeuge-ein-ausblenden.png`), Grafikleiste über
„Werkzeuge zeigen“ aus (`bilder/basebox-werkzeuge-zeigen.png`),
Einstellungen gespeichert (GEOS.INI: `toolLayout`, `showBars`,
`NoteTools`), Programm neu gestartet – beides blieb ausgeblendet.
EN: Options-Menü mit Set up toolbars/Show tools/Save options
(`bilder/basebox-options-en.png`), Gruppe „Notensatz tools“, Stop
wieder eingeblendet, Partitur geöffnet, PC/GEOS sauber zu DOS verlassen.
Maria-Kopie geöffnet, Änderungen verworfen, Originale unverändert
(Hash vorher/nachher gleich). Achtung: Ein alter Programm-Zustand
(`PRIVDATA\STATE`) aus der Vorversion gab hier einmal KR-09 beim Start;
nach Löschen der Zustandsdateien lief alles. **Ob MIDI-Ende und
Werkzeug-Einrichtung auf Johannes' System stimmen, zeigt sein Retest.**
Größen jetzt: DE `notensat.geo` 147.626, DE EC 188.578, EN
`notensen.geo` 147.146, EN EC 188.098 Byte. Nichts hochgeladen, `main`
unverändert, 1.4 bleibt ausgeliefert.

### Werkzeug-Gruppe war inaktiv, schwebender Kasten jetzt vorn (22.12.2026)

Johannes meldete zum vorigen Teststand: Die Noten-Werkzeug-Gruppe an sich
ist inaktiv (nicht nur im schwebenden Werkzeugkasten), die Werkzeuge sind
grau/nicht bedienbar, und der schwebende Werkzeugkasten muss immer im
Vordergrund sein. In Basebox mit der alten Fassung reproduziert: Klick auf
das Achtel-Werkzeug änderte nichts, die Statuszeile blieb bei „Viertel“.

Ursache, in den PC/GEOS-Quellen belegt: Alle zehn Werkzeug-Vorlagen in
`NNoteToolUI` standen mit `GI_states = @default & ~(GS_USABLE | GS_ENABLED)`.
Die GenControl-Bibliothek setzt die sichtbaren Kopien aus dem duplizierten
Block aber nur auf usable (`MSG_GEN_SET_USABLE` in `ProcessChildren`,
`Library/User/Gen/genControl.asm`) und steuert die Bedienbarkeit über die
Werkzeug-Gruppe bzw. die Steuerung. GEOS-eigene Steuerungen (z. B. Schrift
in `Library/Text/UI/uiFont.ui`) nehmen den Vorlagen deshalb nur `-usable`.
Nur IconEd nimmt auch `-enabled` — schaltet seine Kopien dann aber selbst
ausdrücklich mit `MSG_GEN_SET_ENABLED` frei. Genau dieser Teil fehlte hier:
Die Kopien behielten das gelöschte `GS_ENABLED` und blieben auf jeder
Leiste grau. Dazu stand nur `@NToolbar` in der Enable-Liste, sodass eine
Gruppe in schwebendem Kasten/oberer Leiste/Grafikleiste den
Dokumentzustand nicht zuverlässig mitbekam, und der schwebende Kasten
hatte keine Fensterpriorität.

Fix in `Notensat/notensat.goc` (gut deutsch kommentiert, keine neue Logik
in `.goh`): Vorlagen nur noch `& ~GS_USABLE`; `@NNoteControl` zusätzlich in
`NEnableList`, damit die Dokumentsteuerung der Steuerung direkt
`MSG_GEN_SET_ENABLED`/`MSG_GEN_SET_NOT_ENABLED` schickt und die Bibliothek
das an die Gruppe weitergibt, egal wo sie liegt; die Steuerung startet
deaktiviert (kein Dokument offen) und wird mit dem Dokument freigeschaltet.
Neue Methode `MSG_GEN_CONTROL_TWEAK_DUPLICATED_TOOLBOX_UI`: Bei jedem
Aufbau der Gruppe (Start, Ein-/Ausblenden, Leiste wechseln) werden nur die
sichtbaren Kopien gezielt freigeschaltet und Notenwert/Punkt/Werkzeugwahl
synchronisiert; ausgeblendete Werkzeuge werden nicht angesprochen, weil
die Bibliothek sie gleich danach löscht. Schwebender Kasten jetzt
`GIT_COMMAND` mit `ATTR_GEN_WINDOW_CUSTOM_WINDOW_PRIORITY =
WIN_PRIO_ON_TOP` (wie IconEds FloatingToolbox; modale Dialoge bleiben
darüber). `MGCNLT_ACTIVE_LIST` wurde bewusst nicht blind ergänzt: GenControl
verwaltet Active-List/Detach selbst, und die EC-Fassung lief in Basebox
ohne Beschwerde.

Bewiesen hier: Host 0 Fehler (neuer Abschnitt 25: Werkzeug-Kopien
freischalten/Auswahl 13/3/0 Nachrichten wie erwartet), `midi_check.py` in
Ordnung, DE/EN NC/EC 0 Compiler-Warnungen (bekannte Glue-Warnungen
bleiben). Basebox DE: Notenleiste alle aktiv (Notenwert, Punkt, Kreuz,
Pause, Werkzeugwahl, Abspielen/Stopp), Tastatur-Anzeige synchron; Gruppe
in schwebenden Kasten gelegt, Stopp ausgeblendet, Einstellungen
gespeichert, Kasten geöffnet, in Partitur und Titelzeile geklickt, zu
World gewechselt und zurück — Kasten blieb vorn, Werkzeuge aktiv,
Auswahl synchron (`bilder/basebox-werkzeuge-schwebend-aktiv.png`,
`bilder/basebox-werkzeuge-schwebend-vorn.png`); Programm neu gestartet:
Einrichtung blieb, Gruppe sofort aktiv
(`bilder/basebox-werkzeuge-neustart-aktiv.png`); Gruppe auf oberer Leiste
und Grafikleiste ebenfalls aktiv, danach zurück auf die Notenleiste mit
Stopp wieder eingeblendet
(`bilder/basebox-werkzeuge-notenleiste-aktiv.png`). Maria-Kopie geöffnet,
geändert, abgespielt, gestoppt, gespeichert, geschlossen, wieder
geöffnet; Original unverändert (SHA-256 vorher/nachher gleich). PC/GEOS
sauber zu DOS verlassen. EN kurz: nur `notensen.geo` in `WORLD`, neues
Dokument, Achtel/Noten/Abspielen/Stopp, Gruppe „Notensatz tools“ in den
schwebenden Kasten gelegt, Kasten blieb nach Partitur-Klick vorn
(`bilder/basebox-werkzeuge-schwebend-en.png`). DE EC kurz: Start, neues
Dokument, Achtel/Note, Einrichten-Dialog, keine EC-Beschwerde.
**Ob es auf Johannes' System ebenso läuft, zeigt sein Retest** (Basebox ist
schneller und vertauscht Rot/Blau). Größen jetzt: DE `notensat.geo`
147.854, DE EC 189.042, EN `notensen.geo` 147.358, EN EC 188.546 Byte.
Nichts hochgeladen, kein Commit/Push/PR/Merge, `main` unverändert, 1.4
bleibt ausgeliefert. Testliste in `ANLEITUNG.txt`.

### Fünf kleine Werkzeug-Gruppen mit Umbruch (22.12.2026, Version 2.0)

Johannes' Wunsch zum vorigen Stand: Die eine große Gruppe
„Notensatz-Werkzeuge“ in kleinere Gruppen zerlegen, die im schwebenden
Werkzeugkasten umbrechen, wenn man ihn verkleinert — aktiv und im
Vordergrund bleiben muss alles wie bisher.

Umsetzung (`notensat.goc`, deutsch kommentiert, keine neue `.goh`-Logik):
Fünf Steuerungen derselben Klasse `NNoteControlClass` mit neuem
Instanzfeld `NNCI_group` (0–4) für Notenwerte, Zeichen und Pause,
Basiswerkzeuge, Zeichenwerkzeuge und Abspielen (EN: note values, signs
and rest, basic tools, drawing tools, playback). Alle fünf hängen
unsichtbar im Optionen-Menü, stehen auf der Self-Load-Options-Liste und
in `NEnableList` — ohne Dokument grau, mit Dokument aktiv, egal auf
welcher Leiste oder im schwebenden Kasten. Sie starten auf der
Notenleiste; in `NToolGroupList` stehen die vier neuen Gruppen bewusst
am Ende, damit gespeicherte Einrichtungen (`toolLayout` speichert
Gruppennummern) keine falschen Gruppen verschieben. Eigene
INI-Schlüssel je Gruppe: `NoteTools`, `SignTools`, `MouseTools`,
`DrawTools`, `PlayTools`; Merkmal-Bits beginnen je Gruppe bei `0x001`
ohne Lücke (Masken `0x3`, `0x1f`, `0x1`, `0x1`, `0x3`). Die frühere eine
Werkzeugliste ist in Basiswerkzeuge (Zeiger, Noten, Text) und
Zeichenwerkzeuge (sieben Symbole) geteilt; beide Listen sind
`GIGBT_EXCLUSIVE_NONE` und werden über `SyncMouseTools()` auf dieselbe
Wahl synchronisiert, erneuter Klick auf das markierte Symbol lässt die
Markierung stehen. Der schwebende Kasten behält `GIT_COMMAND` und
`WIN_PRIO_ON_TOP`.

Erster Basebox-Versuch mit Umbruch-Hinweisen auch innen in den Gruppen
quetschte die Notenwerte-Gruppe auf zwei Symbole Breite; die inneren
Hinweise sind wieder entfernt, `HINT_ALLOW_CHILDREN_TO_WRAP` steht nur
an den Leisten und am schwebenden Kasten selbst. Jetzt rutscht jede
Gruppe als Ganzes in die nächste Zeile
(`bilder/basebox-werkzeuge-gruppen-umbruch.png`).

Bewiesen hier: Host-Prüfstand 0 Fehler (Abschnitte 24/25: fünf Gruppen
mit 2/5/1/1/2 Werkzeugen, Masken und INI-Schlüsseln, TWEAK-Nachrichten
4/2/5/2/2/1/0 je Gruppe), `midi_check.py` in Ordnung, DE/EN NC und EC
je 0 Compiler-Warnungen. Basebox DE: ohne Dokument grau, mit Dokument
alle fünf Gruppen aktiv; Achtel und Noten `c d e`, Ellipse und Zeiger
deselektieren sich gegenseitig, erneuter Klick bleibt markiert; alle
fünf Gruppen einzeln in den schwebenden Kasten gelegt, Kasten in drei
Breiten verkleinert (zwei und drei Zeilen, Gruppen nie gequetscht), im
schmalen Kasten Viertel, Ellipse, Abspielen und Stopp bedient, nach
Partitur-Klick Kasten vorn und aktiv; Stopp ausgeblendet,
*Einstellungen speichern* (`toolLayout` und `PlayTools` in der
GEOS.INI), Neustart: Gruppen wieder im schwebenden Kasten, sofort
aktiv, Stopp bleibt ausgeblendet. EN kurz: Gruppennamen im
Einrichten-Dialog, schwebender Kasten umgebrochen, Achtel aktiv,
Kasten vorn. DE EC kurz: Start, neues Dokument, schwebender Kasten
umgebrochen, Achtel aktiv, keine EC-Beschwerde. **Ob es auf Johannes'
System ebenso läuft, zeigt sein Retest** (Basebox ist schneller und
vertauscht Rot/Blau). Hinweis zur alten Einrichtung: Eine gespeicherte
Einrichtung aus dem vorigen Stand kann einmal geprüft werden müssen;
ohne gespeicherte Lage starten die Gruppen auf der Notenleiste, und
alte `NoteTools`-Bits außerhalb der Notenwerte-Gruppe maskiert die
Bibliothek weg. Größen: DE `notensat.geo` 149.114, DE EC 190.546,
EN `notensen.geo` 148.634, EN EC 190.066 Byte. Testliste in
`ANLEITUNG.txt`.

### Fehlerprüf-Version läuft, Prüfstand wieder grün (22.12.2026, Version 2.0)

Die EC-Fassung brach schon bei „Neues Dokument“ mit KR-06 ab. Dahinter
steckten mehrere Fehler, die auch in der normalen Version steckten und
dort nur nicht gemeldet wurden:

- `VA_VISIBLE` an Blatt, Noten und Grafikebenen – das dürfen nur
  Fensterobjekte haben. Bei älteren Dateien löscht es `MSG_NB_PREPARE`.
- Das System-Undo ist jetzt ausgeklammert, solange ein Dokument offen ist
  (die Bibliothek benutzte es, bevor es einen Undo-Kontext gab).
- Verschachtelte Grafikbefehle gaben das System-Undo einmal zu oft frei.
- Drei Zugriffe auf nicht verriegelte Speicherblöcke: Werkzeug-Steuerungen
  (jetzt `MSG_NNC_FIND_TOOL`), Auswahlliste und Kinderliste der Ebenen
  (`MSG_NB_SEL_GET`, `MSG_NB_CHILD_GET`).

Der Host-Prüfstand in `test/` ließ sich mit neuerem gcc nicht mehr
übersetzen, und `render.py` stolperte über ein Protokoll ohne Kopfzeile;
beides ist behoben.

### Textrahmen, Fenstertitel, Speichern-Frage (23.12.2026, Version 2.0)

- **Textrahmen:** Nach dem Aufziehen kann man sofort schreiben. Früher nahm
  das Gestenende gleich einen Rückgängig-Schnappschuss auf, beendete damit
  das Schreiben, der leere Rahmen löschte sich, und die Tasten wurden zu
  Noten. Der Schnappschuss kommt jetzt erst nach dem Schreiben. Esc, ein
  Klick daneben oder ein anderes Werkzeug beenden es; Strg+Z nimmt den Text
  zurück. Speichern und automatisches Sichern unterbrechen das Schreiben nicht.
- **Fenstertitel:** kein angehängtes „Keine Partitur“ mehr
  (`GDCF_NAME_ON_PRIMARY` aus); ohne Dokument steht dort nur „Notensatz“.
- **Speichern-Frage:** kommt nur noch nach einer Änderung (`docTouched`).
  Ein unverändertes Dokument wird vor dem Schließen auf den gespeicherten
  Stand zurückgesetzt, die Datei wächst beim Ansehen nicht.
- **KR-06 beim Beenden** (nur EC gemeldet): Die Undo-Sperre je Mausgeste ist
  entfallen; sie blieb nach einem Klick ins Leere manchmal hängen.

### Version 2.1: Triolen und Transponieren (23.12.2026)

Prüfstand: Abschnitte 26 und 27 (Triolen eingeben, markieren, auflösen,
speichern/laden, MIDI hin und zurück ohne und mit Achtel- und
Viertel-Auftakt; Transponieren in allen 15 Tonarten, 12 Intervallen und
beiden Richtungen). In Basebox geprüft: Triolen mit Taste, Knopf und
Markierung, Transponieren-Dialog, Rückgängig, Abspielen, Auftakt 2 = ein
Viertel; auch mit der Fehlerprüf-Version. Nicht geprüft: Klang, Drucker und
echte Hardware. Hinweis: Wer unter 2.0 *Einstellungen speichern* benutzt hat,
muss den Triolen-Knopf eventuell einmal unter *Optionen → Werkzeugleisten
einrichten* einblenden.

## Version 2.0.2 (26. Dezember 2026, Wilfrieds Rückmeldung)

- **Übersetzen:** Die Linien-Attribute haben eine eigene Struktur, die
  zur Bibliothek passt; der Quelltext läuft damit mit altem und neuem
  `grobj.goh`. `nfile.goc` hat ein eigenes Code-Segment (`DocFileCode`),
  vorher brach das Binden ab.
- **Abstürze:** Der Umbau 2.0.1 war vom Stand 2.0 ausgegangen und hatte
  die Korrekturen vom 22. und 23. Dezember überschrieben (KR-06 der
  Fehlerprüf-Version bei „Neu“ und beim Beenden, Info-Fenster, Tippen im
  Textrahmen, Speicher-Rückfrage, Strg-Kürzel). Sie sind wieder da.
- **Flackern:** Cursortasten und Klicks zeichnen nur noch die alte und die
  neue Cursorstelle. Die Statuszeile ist ein Textfeld; als Beschriftung
  ließ sie GEOS jedes Mal das ganze Fenster neu anordnen.
- **Markierung:** Nur noch die Griffe der Bibliothek, wie in GeoDraw.
- **Umrahmen** mit dem Zeiger, **Umschalt** und **C** beim Zeichnen gehen.
- **Aufteilung:** `notensat.goc` ist von 6.600 auf rund 3.700 Zeilen
  geschrumpft; neu sind `nlang.goh` (Texte), `nmenu.goh`, `ndialog.goh`,
  `nbar.goh` (Oberfläche), `nscore.goc` (Partiturdaten, Rückgängig) und
  `ntext.goc` (Text-Werkzeug, Schrift).

## Version 2.0.3 (26. Dezember 2026, zweite Rückmeldung)

- **Linienstärke, Linienart, Pfeilspitzen** stehen wieder in der
  Grafikleiste und wirken: auf die markierten Objekte, ohne Markierung
  auf alle neuen. Ein Rückgängig-Schritt je Änderung.
- **Vieleck** geht wieder: Klick für Klick, Ende mit Doppelklick, Klick
  auf den ersten Punkt, Eingabe oder Esc. Der Schnappschuss für
  Rückgängig hatte das Zeichnen nach dem ersten Klick abgebrochen.
- **Pfeil-Werkzeug** zeichnet eine Spitze.
- **Neuzeichnen:** Pfeil hoch/runter, Vorzeichen und Haltebogen zeichnen
  nur den Takt neu, vorher zweimal die ganze Seite. Ändern sich dabei
  Abstände, wird die Seite neu gezeichnet.
- **Absturz KR-07** beim schnellen Zeichnen behoben: Der Schnappschuss
  für Rückgängig entsteht nie mehr mitten in der nächsten Mausgeste.
- **Buchstaben** geben auch bei markierter Grafik Noten ein; vorher
  lösten d, g, b, f, l, t zusätzlich Befehle der Bibliothek aus.
- **Grenze:** Die Fehlerprüf-Version meldete in einem Dauertest nach
  rund 200 Aktionen mit vielen Vielecken KR-16 (Speicher voll).

## Version 2.1.2 (26. Dezember 2026)

Triolen und Transponieren (2.1) auf dem Stand 2.0.3 zusammengeführt. Die
Rechenregeln stehen in `nops.goc`, der Dialog in `ndialog.goh`.

- **Werkzeuggruppe „Notensatz: Linien“:** Linienstärke, Linienart und
  Pfeilspitzen lassen sich jetzt wie die anderen Gruppen verschieben und
  einzeln ausblenden.
- **Hilfe:** um Triolen, Transponieren, Zusatztasten beim Zeichnen,
  Umrahmen, Grafikebenen und Werkzeuggruppen ergänzt
  (`tools/hilfe_ergaenzen.py` mit `hilfe/ergaenzung-2.1.2-*.json`).
  Meldet Notensatz **HP-02**, liegt in `USERDATA\HELP` noch eine ältere
  „Notensatz Hilfe“: diese löschen und die Dateien aus `fertig` kopieren.

## Version 2.1.3 (27. Dezember 2026)

**KR-16 (Speicher voll)**: Ursache gefunden und deutlich entschärft. Es war
kein Speicherleck, sondern Zerstückelung: Im untersuchten
Fall (Wiederholen, Strg+Y) waren noch rund 60 KB frei, das größte freie Stück
aber nur gut 7 KB, weil viele gesperrte Codeblöcke dazwischen lagen.
Auch beim Rückgängig und beim Abschließen eines Vielecks trat der Fehler auf.

- **Rückgängig-Weg in kleinen Codeblöcken** (`UndoCode`, `SnapCode`,
  `ChangeCode`): Vorher blieben dabei gut 20 KB Code von Notensatz
  gleichzeitig gesperrt.
- **Grafikschicht in sieben Codeblöcken** (`Gfx...Code`) statt in einem
  von 18 KB.
- **Fester Datenblock 19 statt 44 KB:** Der Rechenspeicher für den Klang und
  die Felder zum Umwandeln alter Grafiken werden nur bei Bedarf gesperrt
  bzw. belegt.
- **Rückgängig-Schritte mit viel Grafik** haben jetzt eine Obergrenze
  (`SNAP_GFX_KB`, 200 KB). Bei sehr vielen Grafiken gibt es dadurch weniger
  Schritte zurück.
- **Messung** (Basebox, künstlich weggenommener Speicher, gleicher Ablauf):
  Mit 176 KB weniger stürzte 2.1.2 jedes Mal ab, 2.1.3 läuft durch.
  Mit 192 KB weniger kommt KR-16 auch in 2.1.3 noch vor.

## Version 2.1.4 (27. Dezember 2026)

- **Rückgängig und Wiederholen bleiben am Ort des Geschehens.** Bis 2.1.3
  sprang die Ansicht über das Menü Bearbeiten zum gemerkten Notencursor,
  meist ans Ende der Partitur. Jetzt steht der Cursor an der geänderten
  Stelle, und gerollt wird nur, wenn sie nicht zu sehen ist. Bei Grafik,
  Text und großen Bereichen (Transponieren) bleibt die Ansicht stehen.
- Menü und Tasten (Strg+Z, Strg+Y) verhalten sich dabei gleich.

## Version 2.2 (27. Dezember 2026)

- **Weitere Strophen unter den Noten:** Menü Partitur, „Weitere Strophen“.
  Den Text Zeile für Zeile schreiben, eine Leerzeile trennt die Strophen.
  Jede Strophe wird ein eigener Textrahmen unter dem letzten System, in
  Schrift und Größe des Liedtexts. Mit dem Zeiger lässt sie sich frei
  verschieben. Weitere Strophen kommen später unter die vorhandenen.
- Passt der Block nicht mehr auf die letzte Seite, rückt er nach oben und
  ein Hinweis sagt es; eine zusätzliche leere Seite legt Notensatz nicht an.
- Textrahmen fassen beim Einfügen jetzt 800 statt 400 Zeichen.
- **Grafik mit einem Zug verschieben:** Man muss ein Objekt nicht mehr
  vorher anklicken. Mehrere markierte Objekte wandern jetzt zusammen; bis
  2.1.4 ging dabei die Markierung verloren.
- **Verschieben und Größe ändern sind eigene Rückgängig-Schritte.** Vorher
  nahm Strg+Z mehrere Grafikaktionen auf einmal zurück. Umfärben zählt
  weiterhin nicht als eigener Schritt.
- Beim Bearbeiten eingefügter Textrahmen ist der Hintergrund weiß statt
  schwarz.
- Neues Modul `nverse.goc`; das Dateiformat ist unverändert.

## Version 2.3 (27. Dezember 2026)

- **Akkordsymbole** (Menü Partitur, Taste K): Der Dialog geht mit der
  Eingabetaste Note für Note weiter. Beim Transponieren der ganzen Partitur
  wandern sie mit, auch der Basston (D/Fis). In der deutschen Ausgabe ist B
  der Ton unter H; in der englischen gilt B/Bb, außer es kommt ein H vor.
- **Wiederholungszeichen** (Menü Partitur, Taste W) für den Takt mit dem
  Cursor: Anfang, Ende, 1. und 2. Schluss, Fine, D.C. (al Fine).
- **Abspielen und MIDI** folgen den Wiederholungen. Die MIDI-Datei schreibt
  sie aus; beim Import in Notensatz werden sie wieder zusammengefaltet.
  Beim zweiten Durchgang bekommt die MIDI-Datei die 2. Strophe.
- **Automatisches Sichern** bricht die Wiedergabe nicht mehr ab (außer bei
  sehr großen Stücken).
- Ältere Fassungen können die Dateien lesen. Sie zeigen die neuen Zeichen
  nicht und verlieren sie beim Speichern.
- Grenzen: Akkorde klingen beim Abspielen nicht mit. Dal Segno, Coda und
  mehr als zwei Schlüsse gibt es noch nicht.

## Version 2.3.1 (27. Dezember 2026)

Rückmeldungen von Wilfried und RainerB zu 2.1.4:

- **Markierung hinter den Noten** (Wilfried): Lagen Objekte hinter den Noten,
  waren die Griffe vertauscht. Das markierte Objekt zeigte keine, das vorige
  zeigte welche. Behoben.
- **Aktive Ebene:** Der Haken im Menü Grafik folgt jetzt, wenn ein Klick oder
  „Hinter die Noten legen“ die Ebene wechselt.
- **Impressum** nennt, wer programmiert hat.
- **Fester Speicher** (RainerB): 4608 statt 7264 Byte. Die großen Klang- und
  Notenzeichen-Tabellen liegen in eigenen, verschiebbaren Ressourcen.
- **Quelltext** (RainerB): Ordner nach `pmultiplesource.md`, `.rev`-Dateien,
  globale Variablen mit `g_` und klareren Namen (`hdr` heißt jetzt
  `g_scoreHeader`), Rückgabetyp und Funktionsname in einer Zeile.

## Version 2.4 (27. Dezember 2026)

- **Schleife** (Wunsch von Wilfried): Takte mit dem Zeiger überstreichen, F5
  spielt sie immer wieder. Sie sind am Bildschirm hellblau hinterlegt, im
  Druck nicht. Esc hält an, noch einmal Esc oder ein Klick in die Noten hebt
  sie auf.
- **Ohne Maus:** L (Menü Partitur) markiert den Takt mit dem Cursor. Steht der
  Cursor daneben, erweitert L bis dorthin, steht er darin, hebt L auf.
- Umschließt der Rahmen ein Grafikobjekt, wird wie bisher dieses markiert.
- Wiederholungszeichen gelten in der Schleife nicht. F6 spielt wie sonst.
  Die Schleife wird nicht gespeichert.

## Version 2.4.1 (27. Dezember 2026)

- **Klang repariert** (Johannes): In 2.3.1 und 2.4 kam beim Abspielen nur
  Knistern. Die Tabelle der Tonhöhen lag versehentlich mit in der
  verschiebbaren Ressource, wurde aber ungesperrt gelesen. Dazu sperrte
  `MemLockFixedOrMovable(harmA[i])` den falschen Block (Compiler-Eigenheit).
  `test/tabellen_pruefen.py` meldet solche Zugriffe jetzt.

## Version 2.5 (27. Dezember 2026)

- **Bindebögen** (Taste S, Menü Partitur): S an der ersten Note, S an der
  letzten. Sie stehen auf der Seite der Notenköpfe, weichen den Noten
  dazwischen aus und laufen über den Zeilenwechsel weiter.
- **Vortragszeichen** (Taste V): Fermate, pp p mp mf f ff sfz, lauter und
  leiser werden (Gabeln). Bei Liedtext stehen sie über der Zeile, sonst
  darunter.
- **Abspielen und MIDI** beachten die Lautstärke. Eine Zeile ohne eigene
  Zeichen folgt der Zeile darüber (Klavier: beide Hände).
- Beim Löschen einer Note bleiben Bogen und Lautstärke an den Nachbarn.
- Grenzen: Eine Fermate wird nicht länger gespielt (ab 2.8 schon). Beginnt an der letzten
  Note eines Bogens gleich der nächste, geht das nur über V. Bögen in Bögen
  gibt es nicht. Beim MIDI-Import fremder Dateien entstehen keine Zeichen.
- 2.3 bis 2.4.1 öffnen die Dateien ohne diese Zeichen. Speichert man dort,
  können sie verloren gehen.

## Version 2.5.1 (27. Dezember 2026)

- **Auftakt** (Johannes): In „Partitur einrichten“ steht jetzt eine Auswahl
  nach Notenwerten (1 Achtel, 1 Viertel, ...). Das Zahlenfeld zählte Achtel;
  „1“ für eine Viertel ergab rote Noten. Ist der Auftakt so lang wie ein
  Takt oder länger, sagt das Programm es, statt ihn still wegzulassen.

## Version 2.5.2 (28. Dezember 2026)

- Nur das Info-Fenster: Statt „Programmierung: Claude (KI von
  Anthropic)“ steht dort jetzt „Programmiert mit Hilfe von KI
  (Muse, ChatGPT und Claude)“ (englisch: „Programmed with the help
  of AI (Muse, ChatGPT and Claude)“). Basis ist 2.5.1, alle
  Funktionen, das Logo und die Hilfe sind unverändert.

## Version 2.6 (28. Dezember 2026)

- **Mehrere Noten markieren:** Umschalt mit Pfeil, Pos1 oder Ende, Klick mit
  Umschalt, Ziehen mit Umschalt, Strg+A (ganze Notenzeile). Pfeil hoch/runter,
  Vorzeichen, Notenwert, Punkt, Triole, Haltebogen und Entf wirken auf alle,
  jeweils als ein Rückgängig-Schritt.
- **Ausschneiden, Kopieren, Einfügen** von Noten mit Akkorden, Bögen und
  Lautstärke, auch in eine andere Notenzeile oder Partitur. Liedtext und
  Wiederholungszeichen bleiben, wo sie sind.
- **S** setzt den Bogen über die markierten Noten, **L** ihre Takte als
  Schleife, „Transponieren“ kann nur die markierten Noten.
- **Umschalt+Pfeil unter Basebox:** GEOS meldet dort die Ziffer des
  Ziffernblocks ohne Umschalt. Markieren und „Oktave höher/tiefer“ gingen
  darum mit der Tastatur bisher nicht.
- **Quelltext** (RainerB): Tabellen als `@chunk` in den Resourcen `SynthData`
  und `GlyphData`, gelesen mit `MemLock()` und `LMemDeref()` wie im PDFViewer
  (`crypt.goc`). Kommentare benutzen die Begriffe der SDK-Dokumentation
  (locken statt sperren). `BLOCK`, `CHUNK`, `NH` und andere Konstanten haben
  sprechende Namen.
- Grenze: Markiert wird immer in einer Notenzeile.

## Version 2.7 (31. Dezember 2026)

- **Zwei Stimmen je Notenzeile** (Taste Z), siehe oben. Vorzeichen gelten für
  beide Stimmen; bei Sekunden, verschiedenen Köpfen und gekreuzten Stimmen
  rückt die zweite nach rechts, ein Einklang teilt sich den Kopf. Abspielen,
  Transponieren, Schleife, Kopieren und Rückgängig kennen beide Stimmen.
- **MIDI:** jede zweite Stimme bekommt eine eigene Spur; unser Import holt sie
  an ihren Platz zurück.
- **Ältere Fassungen** (bis 2.6) öffnen solche Partituren ohne die zweite
  Stimme; speichert man dort, ist sie verloren.
- **Links/rechts drehen** war vertauscht (Wilfried).
- **Ganz nach hinten / nach vorn** gilt jetzt über beide Grafikebenen hinweg.
  Vorher blieb ein Objekt vor den Noten auch „ganz hinten“ vor den Noten und
  vor allem, was hinter ihnen liegt (Wilfried).
- **\*.NOT-Datei importieren:** Seit 2.0 ließ sich eine selbst exportierte
  `*.NOT`-Datei nicht wieder einlesen („keine Notensatz-Datei“): Die
  Zwischendatei für die Grafik entstand ohne GEOS-Kopf, `VMOpen` lehnte sie
  ab. Die Dateien selbst waren immer in Ordnung und lassen sich jetzt lesen.
- Grenze: Eine leere zweite Stimme aus lauter Pausen kommt aus MIDI unsichtbar
  zurück, weil MIDI keine Pausen kennt.

## Version 2.8 (31. Dezember 2026)

- **Staccato** (Taste I) und **Akzent** (Taste Y), auch im Dialog
  *Vortragszeichen* (V) und für mehrere markierte Noten. Sie stehen am
  Notenkopf, bei zwei Stimmen außen; Bögen und Fermaten weichen aus.
  Staccato klingt halb so lang, ein Akzent etwas lauter. An einem Haltebogen
  zum nächsten Ton wirkt Staccato nicht.
- **Fermaten werden gehalten:** Die Note klingt doppelt so lang, höchstens eine
  Halbe länger. Alle Stimmen warten so lange, auch in der Schleife.
- **MIDI:** Staccato ist verkürzt geschrieben, die Fermate als langsameres
  Tempo; so klingt beides auch in anderen Programmen. Unser Import stellt die
  geschriebenen Noten wieder her.
- Fassung 2.7 öffnet solche Partituren, zeigt Staccato und Akzente aber nicht.

## Version 2.9 (31. Dezember 2026)

- **Werkzeugleiste links neben den Noten:** *Optionen → Werkzeugleisten
  einrichten*, Gruppe wählen, *Move Tool Group*, *Links neben den Noten*,
  *Apply*. Jede Gruppe darf dorthin. *Einstellungen speichern* behält es,
  *Werkzeuge zeigen* blendet die Leiste aus.

  ![Leiste links](bilder/leiste-links.png)
- Eine unter 2.8 oder früher gespeicherte Einrichtung bleibt gültig.

## Version 2.10 (31. Dezember 2026)

- **Takt- und Tonartwechsel mitten im Stück:** Cursor in den Takt stellen,
  Taste **M** oder *Partitur → Takt- und Tonartwechsel*. Taktart und Tonart
  gelten ab diesem Takt bis zum nächsten Wechsel (höchstens 40). Stellt man
  die Werte des Takts davor wieder ein, verschwindet der Wechsel; im ersten
  Takt ändert man die Angaben am Anfang des Stücks.

  ![Wechsel](bilder/wechsel.png)
- Beginnt mit dem Wechsel eine neue Zeile, steht er auch am Ende der Zeile
  davor. Beim Wechsel nach C-Dur stehen Auflösungszeichen.
- Neue Noten bekommen die Vorzeichen der Tonart, die an ihrer Stelle gilt.
  Bereits geschriebene Noten behalten ihre Tonhöhe. Transponieren der ganzen
  Partitur nimmt die Tonarten mit.
- MIDI: Wechsel werden geschrieben und gelesen, auch aus Dateien anderer
  Programme. Ein kurzer erster Takt (z. B. 1/4 vor 4/4) wird zum Auftakt.
- Ein Wechsel gehört zur **Taktnummer**. Fügt man davor Takte ein, wandert er
  nicht mit (ab 2.11 schon).
- Ältere Fassungen zeigen die Wechsel nicht und verlieren sie beim Speichern.

## Version 2.11 (1. Januar 2027)

- **Takt- und Tonartwechsel wandern mit**, wenn man davor Takte einfügt oder
  löscht, auch Note für Note. Maßgeblich ist die oberste Notenzeile; was man in
  den anderen nachträgt, verschiebt nichts. Genau am Taktanfang des Wechsels
  Eingefügtes gehört zum neuen Abschnitt. Auf Takt 1 rückt ein Wechsel nie.
- **Liedtext für beide Stimmen** einer Notenzeile: Cursor in die Stimme stellen,
  Werkzeug „A“ und unter eine Note klicken, oder *Partitur → Liedtext*. Beim
  Schreiben wechselt **Bild auf/ab** die Stimme. Der Text der zweiten Stimme
  steht unter dem der ersten.

  ![Zwei Texte](bilder/zwei-texte.png)
- **Gabeln** (gibt es seit 2.5 im Fenster Vortragszeichen) jetzt auch direkt:
  Noten markieren, **<** lauter, **>** leiser, noch einmal entfernt sie. Bei
  einer einzelnen Note setzt > wie bisher einen Akzent.
- Behoben: Beim Wechsel zum Text-Werkzeug und zurück blieb das alte Bild stehen.
- Ältere Fassungen zeigen den Text der zweiten Stimme nicht und verlieren ihn
  beim Speichern.

## Version 2.12 (1. Januar 2027, Wilfrieds Rückmeldung)

- **Eine Werkzeug-Gruppe wie in GeoDraw:** Zeiger, Note, Gesangstext und alle
  Grafik-Werkzeuge stehen in der Gruppe *Object Tools* der GEOS-Steuerung, mit
  deren Symbolen. Bis 2.11 stand diese Gruppe zwar unter *Werkzeugleisten
  einrichten*, tat aber nichts; die Werkzeuge lagen in zwei eigenen Gruppen,
  die nun wegfallen.

  ![Werkzeuge](bilder/werkzeuge-2.12.png)
- **„A“ ist wieder der Textrahmen**, wie in GeoDraw. Liedtext und Kopfzeilen
  schreibt man mit dem neuen Symbol **Note mit „La“**.
- Neu dabei: **Drehen, Bogen, Kurve, Spline**.
- Die Grafik-Werkzeuge lassen sich **einzeln ein- und ausblenden**.
- Eine gespeicherte Leisten-Einrichtung wird einmal umgestellt: Die neue Gruppe
  liegt dort, wo vorher Zeiger, Note und Text lagen.

### 2.12.1

- Behoben: Mit den Werkzeugen Note und „La“ geschah bei einem Klick in die
  Partitur nichts.

## Version 2.13 (1. Januar 2027, Rainers Hinweise zum Quelltext)

Keine neuen Funktionen; Partituren und Bedienung bleiben, wie sie sind.

- **Ordner heißen wie das Programm:** `Notensat/` (deutsch, `notensat.geo`) und
  `Notensen/` (englisch, `notensen.geo`).
- **Haupt-Header `notensat.goh`:** Hier fängt man an zu lesen. Er erklärt den
  Aufbau und bindet alle anderen Header in sinnvoller Reihenfolge ein; jedes
  Modul braucht nur noch diese eine Zeile.
- **Gemeinsame Variablen an einer Stelle:** `nstate.goh`, nach Themen geordnet
  und erklärt, mit den Anfangswerten in `Main/nstate.goc`. Was nur ein Modul
  braucht, gehört jetzt diesem Modul allein (`static`, ohne `g_`).

## Version 2.14 (1. Januar 2027, Übersetzung mit ResEdit)

Nach Rainers Hinweis gibt es nur noch **eine** Fassung des Quelltexts, mit
englischen Texten. Die deutsche entsteht daraus mit ResEdit, wie bei den
Programmen im FreeGEOS-Repo.

- Der Compilerschalter `NS_LANG_EN`, `nlang.goh` und der Ordner `Notensen`
  sind weg. Die Texte stehen dort, wo sie gebraucht werden.
- Auch die letzten Texte aus dem C-Code liegen in einer Resource (`StringsUI`),
  mit Hinweisen für Übersetzer (`@localize`).
- Übersetzungsdatei: `Trans/german/NOTENSAT.000`, zum Nachlesen auch als Text.

  ![ResEdit](bilder/resedit.png)
- Programm und Hilfe heißen in jeder Sprache gleich.
- Übersetzt: Notengröße „sehr klein“ (hieß auch deutsch „tiny“).
- Info-Fenster: „2026-27“.

### 2.14.1

- **Hilfe im Aussehen der aktuellen PC/GEOS-Programme** (wie GeoDraw und Icon
  Editor): Themen mit blauem Pfeil, Überschriften mit Linie, URW Sans. Die
  Themen heißen jetzt wie ihre Seiten statt „EINGABE“ oder „DATEIEN“, und
  Verweise im Text sind anklickbar. Gemacht mit `tools/hilfe_gestalten.py`.
- Behoben: **F1** öffnete die Hilfe nicht.
- Ein paar Schreibfehler in der deutschen Hilfe.

## Version 2.15 (2. Januar 2027, MusicXML importieren)

Noten aus anderen Notenprogrammen (Capella, Forte, MuseScore, Sibelius,
Finale ...): **Datei, „MusicXML-Datei importieren“**. Dort vorher als MusicXML
speichern. Gelesen werden `*.xml`, `*.musicxml` (unter DOS `*.MUS`) und gepackt
`*.mxl`. Zum Ausprobieren: `beispiele/PROBE.MXL`.

- **Übernommen:** Noten, Pausen, Akkorde, Triolen, Vorzeichen, zwei Stimmen je
  Notenzeile, Halte- und Bindebögen, Staccato, Akzent, Fermate, Lautstärke und
  Gabeln, Liedtext mit bis zu 6 Strophen, Akkordsymbole, Wiederholungen mit 1.
  und 2. Schluss, Fine und D.C., Auftakt, Takt- und Tonartwechsel, Tempo und die
  Kopfzeilen.
- **Mehr als 4 Notenzeilen:** Das Programm fragt, welche Stimmen es sein sollen.
- **Transponierende Instrumente** stehen zusammen mit anderen so da, wie sie
  klingen; allein so, wie ihr Spieler sie liest.
- **Was nicht geht**, nennt das Programm am Ende: mehr als zwei Stimmen je
  Zeile, Werte unter 1/32, Quintolen, Vorschläge, Schlüsselwechsel im Stück und
  Taktarten, die es hier nicht gibt. Länger als 1500 Noten und Pausen je Stimme
  wird ein Stück nicht.
- Geprüft an 654 Partituren aus der Sammlung des Programms music21 und an
  6500 absichtlich beschädigten Dateien.

  ![Auswahl der Stimmen](bilder/musicxml-stimmen.png)

## Version 2.16 (2. Januar 2027, als MusicXML speichern)

**Datei, „Als MusicXML-Datei speichern“** schreibt die Partitur für andere
Notenprogramme (Capella, Forte, MuseScore, Sibelius, Finale ...).

- **Enthalten:** alles, was der Import aus 2.15 kennt, dazu Balken, sichtbare
  Vorzeichen, Triolenklammern, Seitengröße, Notengröße und Klang. Klavier wird
  eine Stimme mit zwei Zeilen, ein Chor heißt Sopran, Alt, Tenor, Bass.
- **Nicht enthalten:** Grafik, Textrahmen und eigene Schriftarten; die gibt es
  nur in der Partitur selbst.
- Eine Note, die über den Taktstrich reicht (rot), wird dort geteilt und
  gebunden.
- Geprüft: 654 Partituren gespeichert und wieder eingelesen; alle Dateien
  entsprechen der amtlichen Beschreibung von MusicXML 4.0.

## Version 2.17 (2. Januar 2027, Capella-Dateien importieren)

**Datei, „Capella-Datei importieren“** öffnet `*.capx` direkt (unter DOS
`*.CAP`). Zum Ausprobieren: `beispiele/PROBE.CAP`.

- **Übernommen:** Noten, Pausen, Akkorde, Triolen, zwei Stimmen je Zeile, Halte-
  und Bindebögen, Staccato, Akzent, Fermate, Lautstärke, Gabeln, Liedtext mit
  Strophen, Akkordsymbole, Wiederholungen, 1. und 2. Schluss, Fine, Auftakt, Takt-
  und Tonart, Tempo, transponierende Instrumente.
- **Titel und Komponist** sind in Capella einfach Texte. Der größte Text auf der
  Seite oder im ersten Takt wird der Titel, ein rechter der Komponist.
- **Ältere Dateien** (`*.cap`, vor Capella 2004) haben ein anderes Format. Bitte
  in Capella als `*.capx` speichern.
- Geprüft an 18 Testdateien von MuseScore (16 genau gleich; eine enthält
  Quintolen und Ähnliches, die wir runden, bei einer zählt MuseScore die Takte
  anders) und an einem Liedsatz aus music21.
- Im Quelltext: `nxml.goc` und `ncapx.goc` lesen, `nimport.goc` baut daraus die
  Partitur.
