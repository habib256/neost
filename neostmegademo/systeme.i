; Entrée du programme, état du système et silence du YM.
Depart
    pea Demarre
    move.w #38,-(sp)          ; XBIOS Supexec
    trap #14
    addq.l #6,sp
    clr.w -(sp)               ; GEMDOS Pterm0
    trap #1

; Registres à rendre au départ : des mots longs, puis des octets. Les adresses
; tiennent sur un mot signé. Les contrôles des timers viennent en dernier.
Registres
    dc.w $68,$70,$120,$134
    dc.w $8240,$8244,$8248,$824c,$8250,$8254,$8258,$825c,0
    dc.w $8201,$8203,$820a,$8260
    dc.w $fa13,$fa17,$fa07,$fa09,$fa21,$fa19,$fa1b,0

SauveSysteme
    lea Registres(pc),a0
    lea EtatSysteme,a1
.longs
    move.w (a0)+,a2
    cmpa.w #0,a2
    beq.s .octets
    move.l (a2),(a1)+
    bra.s .longs
.octets
    move.w (a0)+,a2
    cmpa.w #0,a2
    beq.s .fini
    move.b (a2),(a1)+
    bra.s .octets
.fini
    rts

RendSysteme
    lea Registres(pc),a0
    lea EtatSysteme,a1
.longs
    move.w (a0)+,a2
    cmpa.w #0,a2
    beq.s .octets
    move.l (a1)+,(a2)
    bra.s .longs
.octets
    move.w (a0)+,a2
    cmpa.w #0,a2
    beq.s .fini
    move.b (a1)+,(a2)
    bra.s .octets
.fini
    rts

; Volume nul sur les trois voix, registres 8 à 10.
YmMuet
    lea $ffff8800.w,a0
    moveq #8,d0
.voix
    move.b d0,(a0)
    clr.b 2(a0)
    addq.b #1,d0
    cmp.b #11,d0
    bne.s .voix
    rts
