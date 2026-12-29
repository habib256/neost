| Sondage du MFP en boucle interne. Code 68000 indépendant de son adresse.
| Sur ST/STE sans pilote série actif, après démarrage à froid, Timer D à 9600.
| [B] MC68901 janvier 1984 fig. 6-4 p. 6-7 : H=L=1 relie SO à SI et TC à RC.
| [F] Pour trancher SS et F/S, comparer les deux lignes, sans présumer du résultat.
        pea     measure(%pc)
        move.w  #38,-(%sp)              | XBIOS Supexec
        trap    #14
        addq.l  #6,%sp
        lea     samples(%pc),%a0
        lea     digits(%pc),%a1
        lea     report(%pc),%a2
        moveq   #23,%d2
format:
        moveq   #0,%d0
        move.b  (%a0)+,%d0
        move.w  %d0,%d1
        lsr.w   #4,%d0
        andi.w  #15,%d1
        move.b  (%a1,%d0.w),(%a2)+
        move.b  (%a1,%d1.w),(%a2)+
        addq.l  #1,%a2
        cmpi.w  #12,%d2
        bne.s   more
        lea     second(%pc),%a2
more:   dbra    %d2,format
        pea     title(%pc)
        move.w  #9,-(%sp)
        trap    #1
        addq.l  #6,%sp
        move.w  #7,-(%sp)               | attendre une touche
        trap    #1
        clr.w   -(%sp)
        trap    #1

measure:
        movem.l %d0-%d7/%a0-%a6,-(%sp)
        move.w  %sr,-(%sp)
        move.w  #0x2700,%sr
        lea     0xfffffa00,%a6
        lea     samples(%pc),%a0
        move.b  7(%a6),%d4              | IERA
        move.b  39(%a6),%d5             | SCR
        move.b  41(%a6),%d6             | UCR
        move.b  43(%a6),%d7             | RSR
        move.b  45(%a6),%d3             | TSR
        move.b  %d4,%d0
        andi.b  #0xe1,%d0
        move.b  %d0,7(%a6)              | écarter les anciennes IRQ série
        ori.b   #0x18,%d0
        move.b  %d0,7(%a6)
        moveq   #1,%d2                  | RE=1, F/S=0, SS=0 puis SS=1
again:
        move.b  #0,43(%a6)
        move.b  #6,45(%a6)
        move.b  #0x80,41(%a6)
        move.b  #0x16,39(%a6)
        move.b  #0xe7,11(%a6)           | IPRA : effacer RX uniquement
        move.b  %d2,43(%a6)
        move.b  #0x16,47(%a6)
        move.b  #7,45(%a6)
        bsr     empty
        move.b  #0x16,47(%a6)
        bsr     empty
        bsr     sample
        move.b  #0x42,47(%a6)
        bsr     empty
        bsr     sample
        move.b  #0x43,47(%a6)
        bsr     empty
        bsr     sample
        move.b  #6,45(%a6)              | finir le quatrième sans remplissage
        move.w  #0xffff,%d1
endwait:
        btst    #4,45(%a6)
        dbne    %d1,endwait
        beq.s   timeout
        bsr     sample
        addq.b  #2,%d2
        cmpi.b  #3,%d2
        beq     again
restore:
        move.b  #0,43(%a6)
        move.b  #0,45(%a6)
        move.b  %d6,41(%a6)
        move.b  %d5,39(%a6)
        move.b  #0xe7,11(%a6)
        move.b  %d4,7(%a6)
        move.b  %d7,43(%a6)
        move.b  %d3,45(%a6)
        move.w  (%sp)+,%sr
        movem.l (%sp)+,%d0-%d7/%a0-%a6
        rts
empty:
        move.w  #0xffff,%d1
poll:   btst    #7,45(%a6)
        dbne    %d1,poll
        bne.s   ready
        addq.l  #4,%sp                  | abandonner le BSR
timeout:
        bra.s   restore                 | les cases non remplies restent FF
ready:  rts
sample:
        moveq   #20,%d1                 | laisser passer le dernier front RC
delay:  dbra    %d1,delay
        move.b  43(%a6),%d0
        move.b  %d0,(%a0)+
        move.b  11(%a6),%d1
        andi.b  #0x18,%d1
        move.b  %d1,(%a0)+
        moveq   #-1,%d1
        tst.b   %d0
        bpl.s   no_data
        move.b  47(%a6),%d1
no_data:
        move.b  %d1,(%a0)+
        move.b  #0xe7,11(%a6)
        rts
digits: .ascii  "0123456789ABCDEF"
samples:.fill   24,1,255
title:  .ascii  "\r\nMFP SYNC: 16 16 42 43\r\nRSR IPRA UDR (FF if empty)\r\nSS=0\r\n"
report: .ascii  "00 00 00 00 00 00 00 00 00 00 00 00\r\nSS=1\r\n"
second: .asciz  "00 00 00 00 00 00 00 00 00 00 00 00\r\nPress a key\r\n"
        .even
