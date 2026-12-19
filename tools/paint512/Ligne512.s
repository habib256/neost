; Afficheur Spectrum 512 : 48 couleurs par ligne, rechargées pendant le balayage.
; Appel pendant la VBL, avant le début de l'affichage. A4 pointe sur la palette 0
; de la ligne 1 : 199 lignes de 48 mots (palettes 0, 1 et 2), puis 16 mots nuls
; pour la bordure du bas. Détruit D0-D7 et A0-A4, A6.
;
; Chaque ligne écrit la palette 1, la palette 2, puis la palette 0 de la ligne
; suivante, par 24 MOVE.L de 20 cycles sans interruption : la couleur c change donc
; tous les 10 pixels, au rythme de la règle du format .SPU (10c + 1 pour c pair,
; 10c - 5 pour c impair, puis 160 pixels plus loin). Les 32 cycles restants
; rechargent les trois pointeurs et bouclent. L'attente après la synchronisation
; cale la première écriture ; regle.py mesure la règle obtenue dans NeoST.
    ifnd ATTENTE512
; [D] Calage de neostmegademo/Ligne512.s @ 89afa74be (depuis : neostgames/demos/neostmegademo), contrôlé par regle.py.
ATTENTE512 equ 74
    endc
Affiche512
    lea $ffff8209.w,a2
    lea $ffff8240.w,a3
    moveq #0,d0
    moveq #16,d1
.sync
    move.b (a2),d0
    beq.s .sync
    sub.w d0,d1
    lsl.w d1,d0
    ; Ligne 0, vide : palette 0 de la ligne 1.
    movem.l (a4)+,d0-d6/a6
    movem.l d0-d6/a6,(a3)
    rept ATTENTE512
    nop
    endr
    move.w #198,d7
.ligne
    movea.l a3,a0
    movea.l a3,a1
    movea.l a3,a2
    rept 8
    move.l (a4)+,(a0)+
    endr
    rept 8
    move.l (a4)+,(a1)+
    endr
    rept 8
    move.l (a4)+,(a2)+
    endr
    nop
    nop
    dbra d7,.ligne
    rts
