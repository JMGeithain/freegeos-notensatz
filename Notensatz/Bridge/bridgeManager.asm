;***********************************************************************
;  PROJEKT:   Notensatz 2.0 fuer FreeGEOS
;  DATEI:     Bridge/bridgeManager.asm - kleine Assembler-Bruecke zu grobj
;
;  MSG_GB_CREATE_GROBJ_TRANSFER_FORMAT hat in grobj.goh eine falsche
;  C-Signatur ("Needs prototype"): Die Nachricht erwartet die
;  VM-Datei in cx und einen Zeiger auf den Ursprung in ss:bp und
;  liefert den VM-Block der Transferkette in ax. Darum dieser
;  Aufruf von Hand, nach dem Muster von VConvert (Breadbox).
;***********************************************************************

include geos.def
include geode.def
include resource.def
include object.def
include graphics.def
include vm.def

UseLib ui.def
UseLib grobj.def

global NGB_CREATEGROBJTRANSFERFORMAT:far

                SetGeosConvention

ASM_TEXT        segment resource

; word NGB_CreateGrObjTransferFormat(optr body, word vmFile,
;                                    PointDWFixed *origin)
; Rueckgabe: VM-Block der Transferkette oder 0.
NGB_CREATEGROBJTRANSFERFORMAT proc far _body:optr, _vmf:word, _origin:fptr
                uses    bx,si,di,bp
                .enter

                movdw   bxsi,_body      ; Body-Objekt
                mov     di,mask MF_CALL ; synchron aufrufen
                mov     cx,_vmf         ; Ziel-VM-Datei
                mov     bp,{word}_origin ; Ursprung (ss:bp, Stapel)
                mov     ax,MSG_GB_CREATE_GROBJ_TRANSFER_FORMAT
                call    ObjMessage      ; ax = Transferkette

                .leave
                ret
NGB_CREATEGROBJTRANSFERFORMAT endp

ASM_TEXT        ends

                SetDefaultConvention
