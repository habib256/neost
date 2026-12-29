| Falcon030 de série, démarrage à froid. Lecture seule de la SDMA.
        pea     sample(%pc)
        move.w  #38,-(%sp)              | Supexec
        trap    #14
        addq.l  #6,%sp
        pea     title(%pc)
        move.w  #9,-(%sp)
        trap    #1
        addq.l  #6,%sp
        move.w  #7,-(%sp)
        trap    #1
        addq.l  #2,%sp
        clr.w   -(%sp)
        trap    #1
sample:
        movem.l %d0-%d3/%a0-%a2,-(%sp)
        lea     digits(%pc),%a0
        lea     bytes(%pc),%a1
        lea     0xffff8902.w,%a2
        moveq   #8,%d3
loop:   move.b  (%a2),%d0
        bsr     hex
        addq.l  #2,%a2
        dbra    %d3,loop
        lea     high(%pc),%a1
        move.w  0xffff8908.w,%d0
        lsr.w   #8,%d0
        bsr     hex
        move.l  0xffff8908.w,%d0        | même lecture que Lockup
        move.l  %d0,%d2
        rol.l   #8,%d0
        bsr     hex
        move.l  %d2,%d0
        lsr.w   #8,%d0
        bsr     hex
        movem.l (%sp)+,%d0-%d3/%a0-%a2
        rts
hex:    moveq   #15,%d1
        and.b   %d0,%d1
        lsr.b   #4,%d0
        andi.w  #15,%d0
        move.b  (%a0,%d0.w),(%a1)+
        move.b  (%a0,%d1.w),(%a1)+
        addq.l  #1,%a1
        rts
digits: .ascii  "0123456789ABCDEF"
title:  .ascii  "\r\nFalcon030 SDMA - even bytes only\r\n"
        .ascii  "02 04 06 08 0A 0C 0E 10 12\r\n"
bytes:  .ascii  "-- -- -- -- -- -- -- -- --\r\n"
        .ascii  "W08 L08 L0A (read at FF8908)\r\n"
high:   .asciz  "-- -- --\r\nPress a key.\r\n"
        .even
