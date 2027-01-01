##############################################################################
#
#  PROJEKT:   Notensatz 2.13 fuer FreeGEOS (englische Fassung)
#  DATEI:     local.mk  -  das Programm heisst "notensen" (8 Zeichen),
#             die EC-Fassung wird als notensec.geo ausgeliefert (8.3)
#
#  Gleicher Quellcode wie die deutsche Fassung (notensat.goc und die
#  .goh-Dateien aus ../Notensat werden in den Bauordner kopiert), nur
#  mit Sprachschalter NS_LANG_EN. GOCFLAGS wirkt auf den GOC-Teil
#  (Menues, Dialoge); der C-Teil bekommt die Sprache in notensat.goh.
#
##############################################################################

GOCFLAGS += -DNS_LANG_EN

#include <$(SYSMAKEFILE)>
