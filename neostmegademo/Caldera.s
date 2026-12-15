Caldera
    move.w Instant,d0
    sub.w #20592,d0
    tst.w Amorced
    bne.s .dessine
    st Amorced
    moveq #-1,d0
    bsr .image
    bra BoucleK
.dessine
    move.l toile,a0
    lea 28800(a0),a0
    move.w #799,d1
    moveq #0,d2
.nettoie
    move.l d2,(a0)+
    dbra d1,.nettoie
    bsr .image
    bra Publie
.image
    pea Motifs
    pea black_ticker
    pea Tables
    move.w d0,-(sp)
    move.l toile,-(sp)
    jsr Arcade
    lea 18(sp),sp
    rts
Amorced dc.w 0
Magma
    movem.l Basalte,d0-d7
    movem.l d0-d7,$ffff8240.w
    bra Fixe
Basalte dc.w $001,$102,$213,$325,$436,$547,$657,$777
    dc.w $411,$711,$741,$763,$776,$024,$057,$377
Arcade incbin "out/caldera.bin"
    even
    section data
Motifs incbin "export/caldera.bin"
    section text
