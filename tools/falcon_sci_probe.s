| Falcon030 sous TOS 4.04. Lancement à froid, sans autre client DSP.
| [B] Atari Falcon030 Toolkit v1.1 DSP.5–16, Dsp_Lock, ExecBoot, Unlock.
        move.w  #104,-(%sp)
        trap    #14
        addq.l  #2,%sp
        tst.w   %d0
        bne     busy
        move.w  #0x1234,-(%sp)
        move.l  #(endcode-dspcode)/3,-(%sp)
        pea     dspcode(%pc)
        move.w  #110,-(%sp)
        trap    #14
        lea     12(%sp),%sp
        pea     receive(%pc)
        move.w  #38,-(%sp)              | Supexec
        trap    #14
        addq.l  #6,%sp
        move.w  #105,-(%sp)
        trap    #14
        addq.l  #2,%sp
        pea     title(%pc)
        bra     print
busy:   pea     locked(%pc)
print:  move.w  #9,-(%sp)
        trap    #1
        addq.l  #6,%sp
        move.w  #7,-(%sp)
        trap    #1
        addq.l  #2,%sp
        clr.w   -(%sp)
        trap    #1

receive:
        movem.l %d0-%d3/%a0-%a1,-(%sp)
        lea     digits(%pc),%a0
        lea     result(%pc),%a1
        moveq   #5,%d3
next:   moveq   #-1,%d2
poll:   btst    #0,0xffffa202.w         | RXDF, attente bornée par mot
        dbne    %d2,poll
        beq     done
        move.l  0xffffa204.w,%d0
        bsr     hex
        dbra    %d3,next
        .ifdef HOST_TEST
        bra     hosttest
        .else
        bra     done
        .endif
        .ifdef HOST_TEST
status: move.b  0xffffa202.w,%d0
        .endif
hex:    moveq   #15,%d1
        and.b   %d0,%d1
        lsr.b   #4,%d0
        andi.w  #15,%d0
        move.b  (%a0,%d0.w),(%a1)+
        move.b  (%a0,%d1.w),(%a1)+
        addq.l  #1,%a1
        rts
        .ifdef HOST_TEST
hosttest:
        | Une fois les six résultats consommés, le DSP boucle sans lire HRX.
        | [B] UM 1990 p. 10-19 à 10-24. TREQ peut lever le niveau 6.
        | Le masquer avant INIT, puis couper la demande avant de rétablir SR.
        move.w  %sr,-(%sp)
        move.w  #0x2700,%sr
        lea     hostresult(%pc),%a1
        clr.b   0xffffa200.w
        bsr     status
        move.b  #0x12,0xffffa207.w
        bsr     status
        move.b  #0x34,0xffffa207.w
        bsr     status
        move.b  #0x80,0xffffa200.w      | INIT seul
        bsr     status
        move.b  #0x82,0xffffa200.w      | INIT et TREQ
        bsr     status
        move.b  #0xa0,0xffffa200.w      | HM0, aucune demande DMA
        bsr     status
        move.b  #0xc0,0xffffa200.w      | HM1
        bsr     status
        move.b  #0xe0,0xffffa200.w      | HM1 et HM0
        bsr     status
        move.b  #0x80,0xffffa200.w
        bsr     status
        move.w  (%sp)+,%sr
        .endif
done:   movem.l (%sp)+,%d0-%d3/%a0-%a1
        rts
digits: .ascii  "0123456789ABCDEF"
locked: .asciz  "DSP busy. Press a key.\r\n"
title:  .ascii  "\r\nFalcon030 SCI 1 - SSR then STXA\r\nRE off/on/late, TX ext/int, STXA\r\n"
result: .ascii  "-- -- -- -- -- --\r\n"
        .ifdef HOST_TEST
        .ascii  "HI ISR: idle TX1 TX2 INIT TREQ HM1/2/3 end\r\n"
hostresult:
        .ascii  "-- -- -- -- -- -- -- -- --\r\n"
        .endif
        .asciz  "-- = timeout. Press a key.\r\n"
        .even
dspcode:
        .incbin "sci.bin"
endcode:
        .even
