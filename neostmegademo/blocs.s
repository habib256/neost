| void transfert(U *source,U *ecran,I n) : n lignes contiguës de 160 octets.
    .text
    .globl transfert
transfert:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    movem.l 48(%sp),%a0-%a1
1:  movem.l (%a0)+,%d0-%d7/%a2-%a6
    movem.l %d0-%d7/%a2-%a6,(%a1)
    movem.l (%a0)+,%d0-%d7/%a2-%a6
    movem.l %d0-%d7/%a2-%a6,52(%a1)
    movem.l (%a0)+,%d0-%d7/%a2-%a6
    movem.l %d0-%d7/%a2-%a6,104(%a1)
    move.l  (%a0)+,156(%a1)
    lea     160(%a1),%a1
    subq.w  #1,56(%sp)
    bne.s   1b
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
