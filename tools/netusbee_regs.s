| Lecture à froid de la RTL8019AS avant pilote, sur ST/STE et NetUSBee.
| [B] LS003.8 p. 10–12, 16–23. Seules écritures : sélection des pages
| par CR, carte arrêtée. Aucune commande DMA, TXP ni programmation de 9346.
        pea     sample(%pc)
        move.w  #38,-(%sp)              | XBIOS Supexec
        trap    #14
        addq.l  #6,%sp
        pea     title(%pc)
        move.w  #9,-(%sp)               | GEMDOS Cconws
        trap    #1
        addq.l  #6,%sp
        move.w  #7,-(%sp)
        trap    #1
        addq.l  #2,%sp
        clr.w   -(%sp)
        trap    #1

sample:
        movem.l %d0-%d2/%a0-%a3,-(%sp)
        move.w  %sr,-(%sp)
        move.w  #0x2700,%sr
        lea     0xfa0000,%a0
        lea     digits(%pc),%a1
        lea     page0(%pc),%a2
        move.b  (%a0),%d0
        bsr     hex
        cmpi.b  #0x21,(%a0)             | ne pas modifier une carte déjà active
        bne     done
        cmpi.b  #0x50,10*512(%a0)
        bne     done
        cmpi.b  #0x70,11*512(%a0)
        bne     done
        .irp    reg,7,4,12,1,2
        move.b  \reg*512(%a0),%d0
        bsr     hex
        .endr
        tst.b   0xfb0000+2*0xe1         | CR page 3, STOP, DMA inactive
        lea     page3(%pc),%a2
        .irp    reg,1,3,4,5,6,13,11
        move.b  \reg*512(%a0),%d0
        bsr     hex
        .endr
        tst.b   0xfb0000+2*0x21         | CR initial
done:   move.w  (%sp)+,%sr
        movem.l (%sp)+,%d0-%d2/%a0-%a3
        rts
hex:    moveq   #15,%d1
        and.b   %d0,%d1
        lsr.b   #4,%d0
        andi.w  #15,%d0
        move.b  (%a1,%d0.w),(%a2)+
        move.b  (%a1,%d1.w),(%a2)+
        addq.l  #1,%a2
        rts
digits: .ascii  "0123456789ABCDEF"
title:  .ascii  "\r\nNetUSBee / RTL8019AS cold start\r\nCR ISR TSR RSR CLDA0 CLDA1\r\n"
page0:  .ascii  "-- -- -- -- -- --\r\n9346CR CONFIG0..4 INTR\r\n"
page3:  .asciz  "-- -- -- -- -- -- --\r\n-- = skipped. Press a key.\r\n"
        .even
