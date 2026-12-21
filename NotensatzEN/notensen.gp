##############################################################################
#
#  PROJEKT:   Notensatz 1.5 fuer FreeGEOS
#  DATEI:     notensen.gp  -  Geode-Parameter fuer den GLUE-Linker
#             Englische Fassung; Quelle ist ../Notensatz/notensat.goc
#             (wird in den Bauordner kopiert), gebaut mit -DNS_LANG_EN,
#             siehe local.mk. Gleicher Token NOTS/NOTD und gleiche
#             Hersteller-ID wie die deutsche Fassung, damit Dokumente
#             austauschbar sind; eine Fassung kommt in WORLD.
#
##############################################################################

name     notensen.app
longname "Notensatz"

# Kennung NOTS mit eigener Hersteller-ID 16506 (Programm und Icon)
tokenchars "NOTS"
tokenid    16506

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

resource AppResource  ui-object
resource Interface    ui-object
resource DialogUI     ui-object
# Die Partitur laeuft im UI-Thread; der Prozess-Thread mischt den Klang
# und kann beim Uebergeben an die Soundkarte kurz blockieren.
resource Content      ui-object
resource ICONRESOURCE ui-object
resource ToolIcons    ui-object
resource DocGroupUI   object
resource GfxUI        ui-object
resource ToolUI       ui-object
resource StringsUI    lmem read-only shared
resource EditCode     code read-only shared
resource ScoreCode    code read-only shared
resource LyricCode    code read-only shared
resource TextCode     code read-only shared
resource DocCode      code read-only shared
resource UICode       code read-only shared
resource GfxCode      code read-only shared
resource GfxEditCode  code read-only shared
resource GfxCmdCode   code read-only shared
resource ClipCode     code read-only shared
resource PlayCode     code read-only shared
resource GfxDrawCode  code read-only shared
resource LayoutCode   code read-only shared
resource QueryCode    code read-only shared
resource GlyphCode    code read-only shared
resource DrawCode     code read-only shared
resource PageCode     code read-only shared
resource FileCode     code read-only shared
resource MidiInCode   code read-only shared
resource MidiBuildCode code read-only shared
resource MidiTextCode code read-only shared
resource SynthCode    code read-only shared

export NContentClass
export NScoreClass
export NTextClass
export NAttrProxyClass
export NColorSelClass
