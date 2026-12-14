# Notensatz für FreeGEOS

Ein Notensatzprogramm in der Art von Capella oder Forte für FreeGEOS
(PC/GEOS 2.x und neuer). Sie geben Noten mit der Computertastatur oder der
Maus ein, und das Programm setzt sie selbst: Taktstriche, Zeilen- und
Seitenumbruch, Hälse, Fähnchen und Balken, Vorzeichen, Pausen, Hilfslinien,
Haltebögen und Akkorde. Die Seiten (DIN A4) lassen sich drucken, die
Partitur als MIDI-Datei speichern und mit den Klängen des
[Klaviers](https://github.com/JMGeithain/freegeos-klavier) abspielen.

![Menuett](bilder/menuett.png)

*(Bilder aus dem Prüfstand; in FreeGEOS mit URW Roman und URW Sans)*

[Am Bildschirm](bilder/bildschirm.png) · [Alle meine Entchen](bilder/entchen.png) ·
[Vorzeichen, Pausen, Akkorde](bilder/vorzeichen.png)

## Installation

`notensat.geo` (oder die Fehlerprüf-Version `notensatec.geo`) aus dem Ordner
`fertig` bzw. aus dem Download *notensatz-geo* unter Actions → *Bauen* in den
Ordner `WORLD` der FreeGEOS-Installation kopieren und im GeoManager
**Notensatz** öffnen. Beispiele zum Öffnen liegen in `beispiele`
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

**Maus:** In der Bedienleiste *Zeiger* – ein Klick auf eine Note markiert sie
(ihr Notenwert lässt sich dann mit den Ziffern oder der Bedienleiste ändern),
ein Klick daneben setzt den Cursor. *Noten setzen* – ein Klick setzt eine
Note der angeklickten Höhe; ein Klick auf eine vorhandene Note fügt den Ton
dem Akkord hinzu.

## Partitur einrichten

Menü *Partitur → Partitur einrichten …*: Titel, Komponist, **Besetzung**
(Violin-, Bass- oder Altschlüssel; Klavier; Duett; Chor mit Sopran, Alt,
Tenor (Violinschlüssel mit 8) und Bass; Melodie und Klavier), **Tonart**
(bis 7 Kreuze oder Be), **Taktart** (1 bis 12 / 2, 4 oder 8), **Auftakt**
(in Achteln), **Tempo**, Klang und Notengröße.

## Was der Satz kann

- Gleichzeitige Noten aller Notenzeilen stehen genau untereinander; der Platz
  richtet sich nach dem Notenwert (eine Halbe bekommt mehr als ein Achtel)
  und nach Vorzeichen, Punkten, Fähnchen und Sekunden.
- Zeilenumbruch nach ganzen Takten, Blocksatz; Seitenumbruch, Taktnummern am
  Zeilenanfang, Seitenzahlen ab Seite 2, Titel, Komponist und Tempoangabe.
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
- Bis zu 4 Notenzeilen, 1500 Noten und Pausen je Notenzeile, 30 Seiten.

## Drucken, MIDI, Abspielen

- **Drucken** (Menü *Datei*): wie jedes FreeGEOS-Programm, Seitenauswahl
  inklusive. Gedruckt wird ohne Cursor und Farben.
- **Als MIDI-Datei speichern …**: Standard-MIDI-Datei, Format 1, 480 Ticks je
  Viertel, Spur 0 mit Tempo, Takt- und Tonart und Titel, dann eine Spur je
  Notenzeile mit dem GM-Programm des Klangs. Gebundene Noten klingen durch.
- **Abspielen** (Bedienleiste, F5) mit den zwölf Klängen des Klaviers
  (Flügel bis Harfe), Hall und Lautstärke im Menü *Klang*. Die klingenden
  Noten werden grün, die Ansicht rollt mit. Beim Eingeben spielt das
  Programm jede Note kurz an (abschaltbar im Menü *Klang*).

## Dateien

Partituren werden als DOS-Dateien `*.NOT` gespeichert (Name 8.3, `.NOT` wird
angehängt): Kennung `NOTSATZ1`, 128 Byte Kopf (Titel, Komponist, Tempo,
Tonart, Takt, Auftakt, Klang, Besetzung, Schlüssel), dann je Notenzeile die
Zahl der Ereignisse und die Ereignisse zu je 16 Byte (Notenwert, Punkt,
Pause, Haltebogen, bis zu 6 Töne als Stufe und Alteration).

Einstellungen (Klang, Hall, Lautstärke, Ausgabe, Ansicht, Anspielen) stehen
beim nächsten Start wieder da (GEOS.INI, Abschnitt `[Notensatz]`).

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

GitHub Actions baut bei jedem Push (`.github/workflows/bauen.yml`) und lässt
den Prüfstand laufen.

## Noch nicht drin

Liedtext, zweite Stimme in einer Notenzeile, Triolen, Dynamik und
Vortragszeichen, Wiederholungen, Taktart- oder Tonartwechsel mitten im Stück,
MIDI-Dateien öffnen, Kopieren und Einfügen, Transponieren.

---

2026 © Johannes Möller, Syhra · Apache-2.0
