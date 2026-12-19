##############################################################################
#
#  PROJEKT:   Notensatz 1.4 fuer FreeGEOS (englische Fassung)
#  DATEI:     local.mk  -  das Programm heisst "notensen" (8 Zeichen),
#             die EC-Fassung wird als notensec.geo ausgeliefert (8.3)
#
#  Gleicher Quellcode wie die deutsche Fassung (notensat.goc und die
#  .goh-Dateien aus ../Notensatz werden in den Bauordner kopiert), nur
#  mit Sprachschalter NS_LANG_EN. GOCFLAGS wirkt auf den GOC-Teil
#  (Menues, Dialoge); der C-Teil bekommt die Sprache ueber die
#  @ifdef-Zeile in notensat.goc selbst.
#
##############################################################################

GEODE    = notensen
GOCFLAGS += -DNS_LANG_EN

#include <$(SYSMAKEFILE)>
