; Mesure de la règle de position de Ligne512.s, par regle.py dans NeoST.
; Ligne y de l'image : index (y - 1) mod 15 + 1 partout. Palette 0 rouge,
; palette 1 verte, palette 2 bleue : chaque ligne montre où l'index change.
    section text
    pea Debut
    move.w #38,-(sp)
    trap #14
    addq.l #6,sp
    clr.w -(sp)
    trap #1
Debut
    move.w #$2700,sr
    clr.b $fffffa07.w
    clr.b $fffffa09.w
    clr.b $ffff8260.w
    move.b #2,$ffff820a.w
    move.l #Ecran+255,d0
    clr.b d0
    move.l d0,a0
    lsr.l #8,d0
    lea $ffff8201.w,a1
    movep.w d0,0(a1)
    move.w #79,d0
.vide
    clr.w (a0)+
    dbra d0,.vide
    moveq #0,d5
    move.w #198,d7
.ligne
    addq.w #1,d5
    cmp.w #16,d5
    bne.s .index
    moveq #1,d5
.index
    moveq #19,d6
.groupe
    moveq #3,d4
    moveq #0,d3
.plan
    moveq #0,d2
    btst d3,d5
    beq.s .zero
    moveq #-1,d2
.zero
    move.w d2,(a0)+
    addq.w #1,d3
    dbra d4,.plan
    dbra d6,.groupe
    dbra d7,.ligne
    lea Palettes,a0
    move.w #198,d7
.palette
    lea Teintes(pc),a1
    moveq #2,d6
.trois
    move.w (a1)+,d2
    clr.w (a0)+
    moveq #14,d4
.seize
    move.w d2,(a0)+
    dbra d4,.seize
    dbra d6,.trois
    dbra d7,.palette
    moveq #15,d4
.fond
    clr.w (a0)+
    dbra d4,.fond
    move.l #Vbl,$70.w
    move.w #$2300,sr
.attend
    bra.s .attend
Teintes dc.w $700,$070,$007
Vbl
    movem.l d0-d7/a0-a6,-(sp)
    lea Palettes,a4
    bsr Affiche512
    movem.l (sp)+,d0-d7/a0-a6
    rte
    include "Ligne512.s"
    section bss
Palettes ds.w 199*48+16
Ecran ds.b 32256
