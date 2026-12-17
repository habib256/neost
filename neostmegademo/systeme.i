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
; $114 (timer C) : les interludes le prennent pendant la lecture des images ; Espace
; pressé à ce moment sort sans passer par leur restauration.
Registres
    dc.w $68,$70,$114,$120,$134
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

; Clavier. La VBL ne lit l'ACIA qu'une fois par trame : un paquet de souris (trois
; octets, dont un déplacement de 57 = $39) ou de joystick la tromperait, et un octet
; arrivé pendant qu'un autre attend écrase Espace (débordement, MC6850). Souris et
; joysticks sont donc coupés le temps de la démo, et chaque VBL vide l'ACIA.
CoupeIkbd
    moveq #$12,d0             ; IKBD : souris coupée
    bsr.s EnvoieIkbd
    moveq #$1a,d0             ; IKBD : joysticks coupés
    bsr.s EnvoieIkbd
    ; Laisser finir un paquet déjà en route (trois octets, 4 ms) puis le jeter.
    move.l #20000,d1
.vide
    btst #0,$fffffc00.w
    beq.s .rien
    tst.b $fffffc02.w
.rien
    subq.l #1,d1
    bne.s .vide
    rts
; Rendre au TOS le mode d'origine de l'IKBD : événements du joystick 1, puis
; souris relative (une commande de souris rend le port 0 à la souris).
RendIkbd
    moveq #$14,d0
    bsr.s EnvoieIkbd
    moveq #$08,d0
    bsr.s EnvoieIkbd
    rts
EnvoieIkbd
    btst #1,$fffffc00.w
    beq.s EnvoieIkbd
    move.b d0,$fffffc02.w
    rts
; Z=0 si une frappe d'Espace ($39) attendait. Lit tout ce que l'ACIA a reçu.
LitClavier
    moveq #0,d1
.lit
    btst #0,$fffffc00.w
    beq.s .fin
    cmp.b #$39,$fffffc02.w
    bne.s .lit
    moveq #1,d1
    bra.s .lit
.fin
    tst.w d1
    rts
