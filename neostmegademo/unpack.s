; Dérouler le bloc LZ4 depuis la fin, puis appliquer les relogements DRI.
    include "out/lengths.i"
    section text
    lea Bloc(pc),a0
    adda.l #FinBloc-Bloc,a0
    lea Bloc(pc),a3
    lea 512(a3),a4
    move.l a4,a1
    adda.l #RAW,a1
.suite
    moveq #0,d4
    move.b -(a0),d4
    move.w d4,d0
    lsr.w #4,d0
    beq.s .distance
    bsr.s .taille
    subq.l #1,d0
.litteraux
    move.b -(a0),-(a1)
    dbra d0,.litteraux
    cmpa.l a3,a0
    beq.s .reloge
.distance
    moveq #0,d1
    move.b -(a0),d2
    move.b -(a0),d1
    lsl.w #8,d1
    move.b d2,d1
    move.l a1,a2
    adda.l d1,a2
    moveq #15,d0
    and.w d4,d0
    bsr.s .taille
    addq.l #3,d0
.copie
    move.b -(a2),-(a1)
    dbra d0,.copie
    sub.l #65536,d0
    bpl.s .copie
    bra.s .suite
.taille
    cmp.w #15,d0
    bne.s .retour
    moveq #0,d1
.plus
    move.b -(a0),d1
    add.l d1,d0
    cmp.b #255,d1
    beq.s .plus
.retour
    rts
.reloge
    move.l a4,d3
    move.l a4,a0
    adda.l #BODY,a0
    move.l a4,a1
    move.l (a0)+,d0
    beq.s .depart
    adda.l d0,a1
.modifie
    add.l d3,(a1)
.suivant
    moveq #0,d0
    move.b (a0)+,d0
    beq.s .depart
    cmp.b #1,d0
    bne.s .court
    lea 254(a1),a1
    bra.s .suivant
.court
    adda.w d0,a1
    bra.s .modifie
.depart
    ; La table des relogements déborde sur le début de la BSS.
    ; Rétablir ces octets avant la lecture des drapeaux de la machine.
    move.l a4,a0
    adda.l #BODY,a0
    move.w #RAW-BODY-1,d0
.nettoie
    clr.b (a0)+
    dbra d0,.nettoie
    jmp (a4)
Bloc
    incbin "out/block.bin"
FinBloc
    even
    section bss
    ds.b TOTAL+512-(FinBloc-Bloc)+2
    end
