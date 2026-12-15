    include "out/forge.i"
; Une colonne par image après le vol. Le terrain n'est plus utilisé.
Progres dc.l 0
PagesForge dc.w 3
PrepareForge
    move.l Progres,d0
    cmp.l #FinCache2,d0
    bhs .fin
    lea black_ticker,a1
    adda.l d0,a1
    moveq #4,d2
    move.w #36*4-1,d3
    lea Fonte,a0
    cmp.l #FinCache0,d0
    blo.s .source
    move.w #22*4-1,d3
    cmp.l #FinCache1,d0
    blo.s .source
    moveq #2,d2
    moveq #63,d3
    sub.l #FinCache1,d0
    lsr.l #1,d0
    adda.l #Police2,a0
.source
    lsr.l #3,d0
    adda.l d0,a0
    moveq #0,d1
.phase
    move.l a0,a2
    move.w d3,d4
    moveq #16,d6
    sub.w d1,d6
.gauche
    move.w (a2)+,d5
    lsl.w d1,d5
    move.w d5,(a1)+
    dbra d4,.gauche
    move.l a0,a2
    move.w d3,d4
.droite
    move.w (a2)+,d5
    lsr.w d6,d5
    move.w d5,(a1)+
    dbra d4,.droite
    add.w d2,d1
    cmp.w #16,d1
    blo.s .phase
    suba.l #black_ticker,a1
    move.l a1,Progres
.fin
    rts

; Pour chaque colonne, réunir la fin du glyphe et le début du suivant.
bande macro
    move.l toile,a2
    adda.w #160*\1,a2
    move.w Instant,d0
    sub.w #13524,d0
    ifeq \4-Cache2
    ; Remonter la bande des musiciens sans retourner les glyphes.
    neg.w d0
    add.w #3999,d0
    endc
    move.w d0,d1
    and.w #\3-1,d1
    mulu #16*\2,d1
    lea black_ticker+\4,a4
    adda.w d1,a4
    lsr.w #\5,d0
    add.w d0,d0
    lea Flux+\6,a3
    adda.w d0,a3
    moveq #19,d7
    moveq #0,d0
    move.w (a3)+,d0
    lsl.l #2,d0
    lea 0(a4,d0.l),a1
.col\@
    move.l a1,a0
    moveq #0,d0
    move.w (a3)+,d0
    lsl.l #2,d0
    lea 0(a4,d0.l),a1
    move.l a1,a5
    lea 8*\2(a5),a5
n set 0
    rept \2
    move.l (a0)+,d1
    or.l (a5)+,d1
    move.l d1,n(a2)
    move.l (a0)+,d1
    or.l (a5)+,d1
    move.l d1,n+4(a2)
n set n+160
    endr
    addq.l #8,a2
    dbra d7,.col\@
    endm

Gratitude
    tst.w PagesForge
    beq.s .roule
    subq.w #1,PagesForge
    move.l toile,a0
    lea Rails,a1
    move.w #1439,d7
.rail
    move.l (a1)+,(a0)+
    dbra d7,.rail
    moveq #0,d0
    move.w #5999,d7
.fond
    move.l d0,(a0)+
    dbra d7,.fond
    move.w #1439,d7
.bas
    move.l (a1)+,(a0)+
    dbra d7,.bas
    move.w #999,d7
.noir
    move.l d0,(a0)+
    dbra d7,.noir
.roule
    bande 54,36,4,Cache0,2,Texte0
    bande 101,22,4,Cache1,2,Texte1
    bande 151,16,8,Cache2,3,Texte2
    bra Publie
    section data
Fonte equ black_ticker+FinCache2
Flux equ Fonte+27840
Rails equ Flux+5132
PoliceLZ incbin "out/fontes.lz"
    even
    section text
