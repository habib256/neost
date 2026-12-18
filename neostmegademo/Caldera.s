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
    ; Battement des tuyères et des noyaux sans ajouter de motifs au cache.
    move.w Temps,d0
    lsr.w #1,d0
    and.w #14,d0
    move.w Feu(pc,d0.w),$ffff8258.w
    move.w Jet(pc,d0.w),$ffff825e.w
    bra Fixe
Feu dc.w $752,$763,$774,$776,$777,$776,$774,$763
Jet dc.w $267,$377,$477,$577,$677,$577,$477,$377
Basalte dc.w $001,$000,$112,$223,$334,$455,$566,$777
    dc.w $310,$621,$741,$763,$776,$025,$057,$477
Arcade incbin "out/caldera.bin"
    even
    section data
Motifs incbin "export/caldera.bin"
    section text
