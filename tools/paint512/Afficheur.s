; Programme AUTO Spectrum 512 autonome, assemblé en binaire par gen_prg.py.
; makeDisk ajoute à cet en-tête et à ce code les 51 104 octets d'un .SPU.

TAILLE_BITMAP equ 32000
NB_MOTS_PALETTE equ 199*48
TAILLE_PALETTES equ 2*NB_MOTS_PALETTE
QUEUE_PALETTE equ 32

    ; En-tête GEMDOS. Le code est relatif au PC, sans table de relocation.
    dc.w $601a
    dc.l Spu-Depart,TAILLE_BITMAP+TAILLE_PALETTES
    dc.l QUEUE_PALETTE+256+TAILLE_BITMAP  ; BSS : queue nulle puis écran aligné
    dc.l 0,0,0                         ; symboles, réservé, drapeaux
    dc.w 1
Depart
    pea Demarre(pc)
    move.w #38,-(sp)                  ; XBIOS Supexec
    trap #14
    addq.l #6,sp
    clr.w -(sp)                       ; GEMDOS Pterm0
    trap #1

Demarre
    move.w #$2700,sr
    clr.b $fffffa07.w
    clr.b $fffffa09.w

    lea Spu(pc),a0
    lea TAILLE_BITMAP(a0),a5
    movea.l a5,a1
    move.w #NB_MOTS_PALETTE-1,d0
.teinte
    andi.w #$0fff,(a1)+               ; conserver les demi-teintes sur STE
    dbra d0,.teinte
    lea QUEUE_PALETTE+255(a1),a1
    move.l a1,d1
    clr.b d1
    movea.l d1,a1
    move.w #TAILLE_BITMAP/4-1,d0
.copie
    move.l (a0)+,(a1)+
    dbra d0,.copie

    clr.b $ffff8260.w                 ; basse résolution couleur
    move.b #2,$ffff820a.w             ; 50 Hz
    lsr.l #8,d1
    lea $ffff8201.w,a1
    movep.w d1,0(a1)
    lea Vbl(pc),a0
    move.l a0,$70.w
.attend
    stop #$2300
    bra.s .attend

Vbl
    movea.l a5,a4                     ; Affiche512 préserve A5
    bsr Affiche512
    rte

    include "Ligne512.s"
Spu
