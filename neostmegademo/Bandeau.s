; Un pixel par VBL. La rotation à travers X transmet le pixel entre les mots
; en partant du bord droit. MOVE ne change pas X.
Defilement
    move.l ProchaineColonne,a2
    ifd SHOW
    ; Le texte reste en caractères, la fonte donne ses huit colonnes.
    moveq #0,d0
    move.b (a2),d0
    lsl.w #3,d0
    move.w Colonne,d1
    add.w d1,d0
    lea Glyphes-256,a3
    move.b 0(a3,d0.w),d0
    addq.w #1,d1
    and.w #7,d1
    move.w d1,Colonne
    bne.s .meme
    addq.l #1,a2
    else
    moveq #0,d0
    move.b (a2)+,d0
    endc
    cmp.l #FinTexte,a2
    blo.s .suite
    lea Texte,a2
.suite
    move.l a2,ProchaineColonne
.meme
    move.l face,a0
    ifd SHOW
    lea 186*160(a0),a0
    else
    lea 186*160(a0),a0
    endc
    lea FinLignes,a1
    ; Le masque de chaque ligne est distribué sur les quatre plans.
    lea Encres,a3
    move.w Temps,d3
    lsr.w #1,d3
    and.w #15,d3
    ifd SHOW
    lsl.w #2,d3
    adda.w d3,a3
    lea 8*160(a0),a0
    moveq #0,d4
    moveq #7,d1
.ligne
    move.l (a3)+,a4
    lsr.b #1,d0
    jsr (a4)
    dbra d1,.ligne
    rts
Encres
    include "out/encres.i"
    else
    lsl.w #3,d3
    adda.w d3,a3
    moveq #7,d1
.ligne
    movem.w (a3)+,d4-d7
    lsr.b #1,d0
n set 152
    rept 20
    roxl.w -(a1)
    move.w (a1),d2
    move.w d2,d3
    and.w d4,d3
    move.w d3,n+7*160(a0)
    move.w d2,d3
    and.w d5,d3
    move.w d3,n+2+7*160(a0)
    move.w d2,d3
    and.w d6,d3
    move.w d3,n+4+7*160(a0)
    and.w d7,d2
    move.w d2,n+6+7*160(a0)
n set n-8
    endr
    lea -160(a0),a0
    dbra d1,.ligne
    rts
Encres incbin "export/encres.bin"
    endc
ProchaineColonne dc.l 0
    ifd SHOW
Colonne dc.w 0
    endc
LignesTexte dcb.w 160,0
FinLignes
    section data
    ifd SHOW
Texte incbin "export/megademo.raw"
FinTexte
    even
Glyphes incbin "export/colonnes.bin"
    else
Texte incbin "export/bande.raw"
FinTexte
    endc
    section text

