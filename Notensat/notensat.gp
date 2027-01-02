##############################################################################
#
#  PROJEKT:   Notensatz 2.17 fuer FreeGEOS
#  DATEI:     notensat.gp  -  Geode-Parameter fuer den GLUE-Linker
#
##############################################################################

name     notensat.app
longname "Notensatz"

# Kennung NOTS mit eigener Hersteller-ID 16506 (Programm und Icon)
tokenchars "NOTS"
tokenid    16506

# platform geos201: damit laeuft die App auch unter BBX 4.13
# (Hinweis von RainerB, der die Angabe bei 1.4 selbst ergaenzen
# musste). Glue prueft damit die Protokollnummern der Bibliotheken
# gegen diese Plattform.
platform geos201

type   appl, process, single
class  NProcessClass
appobj NApp

heapspace 6000
stack     6000

library geos
library ui
library ansic
library sound
library spool
library text
library color
library grobj
library ruler

resource AppResource  ui-object
resource Interface    ui-object
resource DialogUI     ui-object
# Blatt, Noten, Head, Bodies und Dokument laufen in einem Faden
# (Prozess, wie GeoDraw/DupGrObj): Nur so stimmen Zeichenreihenfolge,
# synchrone Body-Aufrufe und der ss:bp-Ursprung der Transferkette.
# Als UI-Objekt malte NScore aus einem anderen Faden weiss ueber die
# neue Linie und synchrone Aufrufe endeten mit KR-09 (21.12.2026).
resource Content      object
resource DisplayUI    ui-object
resource ICONRESOURCE ui-object
resource ToolIcons    ui-object
resource DocGroupUI   object
resource GfxUI        ui-object
# Grafikschicht (ngrobj.goc): Head und Blatt als Oberflaechen-Objekte,
# die beiden Bodies mit dem Attribut-Manager als Vorlage, die je
# Dokument in dessen VM-Datei dupliziert wird (wie in GeoDraw).
resource GfxHeadUI    object
resource BodyGOAM     object read-only shared
resource ToolUI       ui-object
resource NNoteToolUI  ui-object
resource ExtraToolUI  ui-object
resource StringsUI    lmem read-only shared
resource EditCode code read-only shared
resource NotesCode code read-only shared
resource NoteOpsCode code read-only shared
resource ScoreCode code read-only shared
resource LyricCode code read-only shared
resource TextCode code read-only shared
resource DocCode code read-only shared
resource DocFileCode code read-only shared
resource UICode code read-only shared
# GfxCode nicht shared/read-only: Die Grafikschicht haelt ihren
# Zustand in statischen Variablen, die Methoden (Kernel-Dispatch)
# und direkte Aufrufe gemeinsam sehen muessen. Als shared
# Resource gab es zwei Datenkopien - Aenderungsmeldungen und
# Undo liefen ins Leere.
resource ClipCode code read-only shared
resource VerseCode code read-only shared
resource MarkCode code read-only shared
resource ChordCode code read-only shared
resource PlanCode code read-only shared
resource LoopCode code read-only shared
resource ExprCode code read-only shared
resource SelectCode code read-only shared
resource VoiceCode code read-only shared
resource MeterCode code read-only shared
resource SlurCode code read-only shared
resource MidiOutCode code read-only shared
resource PlayCode code read-only shared
resource LayoutCode code read-only shared
resource QueryCode code read-only shared
resource GlyphCode code read-only shared
resource DrawCode code read-only shared
resource PageCode code read-only shared
resource FileCode code read-only shared
resource SnapCode code read-only shared
resource UndoCode code read-only shared
resource ChangeCode code read-only shared
resource MidiInCode code read-only shared
resource UnzipCode code read-only shared
resource XmlReadCode code read-only shared
resource XmlScanCode code read-only shared
resource ImportScanCode code read-only shared
resource ImportCode code read-only shared
resource ImportDialogCode code read-only shared
resource CapellaCode code read-only shared
resource XmlOutCode code read-only shared
resource MidiBuildCode code read-only shared
resource MidiTextCode code read-only shared
resource SynthCode code read-only shared
resource GfxCode code read-only shared
resource GfxAttrCode code read-only shared
resource GfxMouseCode code read-only shared
resource GfxMenuCode code read-only shared
resource GfxDrawCode code read-only shared
resource GfxTransCode code read-only shared
resource GfxOldCode code read-only shared
# Klang- und Notenzeichen-Tabellen als Chunks; nur gelockt, waehrend
# sie gelesen werden (frueher in dgroup)
resource SynthData lmem read-only shared
resource GlyphData lmem read-only shared
resource XmlData lmem read-only shared

export NContentClass
export g_curDoc
export NScoreClass
export NTextClass
export NAttrProxyClass
export NColorSelClass
export NNoteControlClass
export NGToolControlClass
export NHeadClass
export NBodyClass
export NSheetClass



